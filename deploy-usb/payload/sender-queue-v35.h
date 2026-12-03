/* Independent output worker. The producer transfers ownership of decrypted
 * buffers; it never calls the packetizer, pacing sleeps or network sender.
 * All decoder/output state belongs to the worker. No video is written to disk. */
#ifndef SENDER_QUEUE_V35_H
#define SENDER_QUEUE_V35_H
#include <pthread.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <errno.h>
#define STREAM_QUEUE_BYTES (8u*1024u*1024u)
#define STREAM_QUEUE_ITEMS 128u
#define STREAM_QUEUE_CONFIG 4096u
#define STREAM_QUEUE_AGE_US 250000u
#define STREAM_QUEUE_PREFILL_US 60000u
typedef struct StreamItem {
 struct StreamItem *next;uint8_t *data;size_t size;uint64_t timestamp,queued_us;int config,idr;
} StreamItem;
typedef struct {
 uint64_t accepted,completed,dropped,overflows,stale,resets,failures,max_age_us,max_bytes,max_items;
 size_t live_bytes,live_items;
} StreamQueueStats;
typedef struct {
 void (*config)(const uint8_t *,size_t);
 int (*frame)(const uint8_t *,size_t,uint64_t);
 void (*reset)(void);
 void (*idle)(void);
} StreamCallbacks;
static struct {
 pthread_mutex_t lock;pthread_cond_t cond;pthread_t thread;
 int created,running,need_idr,prefilled,reset_pending;
 StreamItem *head,*tail;
 uint8_t config[STREAM_QUEUE_CONFIG],reset_config[STREAM_QUEUE_CONFIG];size_t config_size,reset_size;
 unsigned nal_width;StreamCallbacks callbacks;StreamQueueStats stats;
} g_stream_queue={.lock=PTHREAD_MUTEX_INITIALIZER};
static uint64_t stream_queue_now(void){struct timespec t;if(clock_gettime(CLOCK_MONOTONIC,&t)||t.tv_sec<0)return 0;return (uint64_t)t.tv_sec*1000000+(uint64_t)t.tv_nsec/1000;}
static void stream_item_destroy(StreamItem *item){
 if(!item)return;
 volatile uint8_t *p=item->data;for(size_t i=0;i<item->size;i++)p[i]=0;
 free(item->data);free(item);
}
static void stream_clear_locked(void){
 while(g_stream_queue.head){StreamItem *p=g_stream_queue.head;g_stream_queue.head=p->next;g_stream_queue.stats.live_bytes-=p->size;g_stream_queue.stats.live_items--;g_stream_queue.stats.dropped++;stream_item_destroy(p);}
 g_stream_queue.tail=NULL;
}
static void stream_reset_locked(void){
 stream_clear_locked();g_stream_queue.need_idr=1;g_stream_queue.prefilled=0;g_stream_queue.reset_pending=1;
 g_stream_queue.reset_size=g_stream_queue.config_size;
 memcpy(g_stream_queue.reset_config,g_stream_queue.config,g_stream_queue.config_size);
 g_stream_queue.stats.resets++;
}
static void stream_queue_reject(int config){
 pthread_mutex_lock(&g_stream_queue.lock);
 if(g_stream_queue.running){
  if(config){g_stream_queue.config_size=0;g_stream_queue.nal_width=0;}
  g_stream_queue.stats.failures++;stream_reset_locked();pthread_cond_signal(&g_stream_queue.cond);
 }
 pthread_mutex_unlock(&g_stream_queue.lock);
}
static void stream_queue_stats(StreamQueueStats *out){pthread_mutex_lock(&g_stream_queue.lock);*out=g_stream_queue.stats;pthread_mutex_unlock(&g_stream_queue.lock);}
static void stream_wait_locked(uint64_t wait_us){
 struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);uint64_t ns=(uint64_t)t.tv_nsec+wait_us*1000;
 t.tv_sec+=(time_t)(ns/1000000000);t.tv_nsec=(long)(ns%1000000000);
 pthread_cond_timedwait(&g_stream_queue.cond,&g_stream_queue.lock,&t);
}
static void *stream_queue_worker(void *unused){
 (void)unused;
 for(;;){
  if(g_stream_queue.callbacks.idle)g_stream_queue.callbacks.idle();
  pthread_mutex_lock(&g_stream_queue.lock);
  if(!g_stream_queue.running){stream_clear_locked();pthread_mutex_unlock(&g_stream_queue.lock);break;}
  if(g_stream_queue.reset_pending){
   uint8_t config[STREAM_QUEUE_CONFIG];size_t n=g_stream_queue.reset_size;
   memcpy(config,g_stream_queue.reset_config,n);g_stream_queue.reset_pending=0;
   pthread_mutex_unlock(&g_stream_queue.lock);
   g_stream_queue.callbacks.reset();if(n)g_stream_queue.callbacks.config(config,n);
   memset(config,0,sizeof(config));continue;
  }
  StreamItem *item=g_stream_queue.head;
  if(!item){stream_wait_locked(100000);pthread_mutex_unlock(&g_stream_queue.lock);continue;}
  uint64_t now=stream_queue_now();
  if(!now || now<item->queued_us || now-item->queued_us>STREAM_QUEUE_AGE_US){
   g_stream_queue.stats.stale++;stream_reset_locked();pthread_mutex_unlock(&g_stream_queue.lock);continue;
  }
  if(!item->config && !g_stream_queue.prefilled && now-item->queued_us<STREAM_QUEUE_PREFILL_US){
   stream_wait_locked(STREAM_QUEUE_PREFILL_US-(now-item->queued_us));pthread_mutex_unlock(&g_stream_queue.lock);continue;
  }
  if(!item->config)g_stream_queue.prefilled=1;
  g_stream_queue.head=item->next;if(!g_stream_queue.head)g_stream_queue.tail=NULL;
  if(now-item->queued_us>g_stream_queue.stats.max_age_us)g_stream_queue.stats.max_age_us=now-item->queued_us;
  pthread_mutex_unlock(&g_stream_queue.lock);
  int result=0;
  if(item->config)g_stream_queue.callbacks.config(item->data,item->size);
  else result=g_stream_queue.callbacks.frame(item->data,item->size,item->timestamp);
  size_t size=item->size;stream_item_destroy(item);
  pthread_mutex_lock(&g_stream_queue.lock);
  g_stream_queue.stats.live_bytes-=size;g_stream_queue.stats.live_items--;
  if(result<0){g_stream_queue.stats.failures++;stream_reset_locked();}
  else g_stream_queue.stats.completed++;
  pthread_mutex_unlock(&g_stream_queue.lock);
 }
 return NULL;
}
static int stream_queue_start(StreamCallbacks callbacks){
 if(!callbacks.frame||!callbacks.config||!callbacks.reset)return -1;
 pthread_mutex_lock(&g_stream_queue.lock);
 if(g_stream_queue.created){pthread_mutex_unlock(&g_stream_queue.lock);return -1;}
 pthread_condattr_t attr;int ok=pthread_condattr_init(&attr);
 if(ok){pthread_mutex_unlock(&g_stream_queue.lock);return -1;}
 ok=pthread_condattr_setclock(&attr,CLOCK_MONOTONIC);
 if(!ok)ok=pthread_cond_init(&g_stream_queue.cond,&attr);
 pthread_condattr_destroy(&attr);
 if(ok){pthread_mutex_unlock(&g_stream_queue.lock);return -1;}
 memset(&g_stream_queue.stats,0,sizeof(g_stream_queue.stats));g_stream_queue.head=g_stream_queue.tail=NULL;
 g_stream_queue.config_size=g_stream_queue.reset_size=0;g_stream_queue.nal_width=0;
 g_stream_queue.need_idr=1;g_stream_queue.prefilled=0;g_stream_queue.reset_pending=0;
 g_stream_queue.callbacks=callbacks;g_stream_queue.running=1;
 int status=pthread_create(&g_stream_queue.thread,NULL,stream_queue_worker,NULL);
 if(status){g_stream_queue.running=0;pthread_cond_destroy(&g_stream_queue.cond);pthread_mutex_unlock(&g_stream_queue.lock);return -1;}
 g_stream_queue.created=1;pthread_mutex_unlock(&g_stream_queue.lock);return 0;
}
static void stream_queue_stop(void){
 pthread_mutex_lock(&g_stream_queue.lock);int created=g_stream_queue.created;
 if(created){g_stream_queue.running=0;pthread_cond_broadcast(&g_stream_queue.cond);}
 pthread_mutex_unlock(&g_stream_queue.lock);
 if(!created)return;
 pthread_join(g_stream_queue.thread,NULL);
 pthread_mutex_lock(&g_stream_queue.lock);g_stream_queue.created=0;g_stream_queue.config_size=0;g_stream_queue.reset_size=0;
 memset(g_stream_queue.config,0,sizeof(g_stream_queue.config));memset(g_stream_queue.reset_config,0,sizeof(g_stream_queue.reset_config));
 pthread_cond_destroy(&g_stream_queue.cond);pthread_mutex_unlock(&g_stream_queue.lock);
}
/* Return0 on acceptance or deliberate dependent-picture suppression. Only
 * accepted buffers are consumed (set toNULL). Invalid/lifecycle failures -1. */
static int stream_queue_submit(uint8_t **body,size_t size,uint64_t timestamp,int config){
 if(!body||!*body||!size || size>STREAM_QUEUE_BYTES){stream_queue_reject(config);return -1;}
 StreamItem *item=calloc(1,sizeof(*item));if(!item){stream_queue_reject(config);return -1;}
 item->data=*body;item->size=size;item->timestamp=timestamp;item->config=config;item->queued_us=stream_queue_now();
 pthread_mutex_lock(&g_stream_queue.lock);
 if(!g_stream_queue.running || !item->queued_us){pthread_mutex_unlock(&g_stream_queue.lock);free(item);return -1;}
 if(config){
  if(size>STREAM_QUEUE_CONFIG || size<7 || (*body)[0]!=1 || (((*body)[4]&3)+1)==3){pthread_mutex_unlock(&g_stream_queue.lock);free(item);stream_queue_reject(1);return -1;}
  if(size==g_stream_queue.config_size && !memcmp(*body,g_stream_queue.config,size)){pthread_mutex_unlock(&g_stream_queue.lock);free(item);return 0;}
  memcpy(g_stream_queue.config,*body,size);g_stream_queue.config_size=size;g_stream_queue.nal_width=((*body)[4]&3)+1;
 }else{
  unsigned width=g_stream_queue.nal_width;size_t pos=0;int invalid=!width;
  while(!invalid && pos<size){
   if(size-pos<width){invalid=1;break;}
   uint32_t n=0;for(unsigned i=0;i<width;i++)n=(n<<8)|(*body)[pos++];
   if(!n || n>size-pos){invalid=1;break;}
   if(((*body)[pos]&31)==5)item->idr=1;pos+=n;
  }
  if(invalid){stream_reset_locked();g_stream_queue.stats.dropped++;pthread_cond_signal(&g_stream_queue.cond);pthread_mutex_unlock(&g_stream_queue.lock);free(item);return -1;}
 }
 if(g_stream_queue.stats.live_items>=STREAM_QUEUE_ITEMS || size>STREAM_QUEUE_BYTES-g_stream_queue.stats.live_bytes){g_stream_queue.stats.overflows++;stream_reset_locked();}
 if(g_stream_queue.stats.live_items>=STREAM_QUEUE_ITEMS || size>STREAM_QUEUE_BYTES-g_stream_queue.stats.live_bytes || (!config && g_stream_queue.need_idr && !item->idr)){
  g_stream_queue.stats.dropped++;pthread_cond_signal(&g_stream_queue.cond);pthread_mutex_unlock(&g_stream_queue.lock);free(item);return 0;
 }
 if(!config && item->idr)g_stream_queue.need_idr=0;
 if(g_stream_queue.tail)g_stream_queue.tail->next=item;else g_stream_queue.head=item;
 g_stream_queue.tail=item;g_stream_queue.stats.live_bytes+=size;g_stream_queue.stats.live_items++;g_stream_queue.stats.accepted++;
 if(g_stream_queue.stats.live_bytes>g_stream_queue.stats.max_bytes)g_stream_queue.stats.max_bytes=g_stream_queue.stats.live_bytes;
 if(g_stream_queue.stats.live_items>g_stream_queue.stats.max_items)g_stream_queue.stats.max_items=g_stream_queue.stats.live_items;
 *body=NULL;pthread_cond_signal(&g_stream_queue.cond);pthread_mutex_unlock(&g_stream_queue.lock);return 0;
}
#endif
