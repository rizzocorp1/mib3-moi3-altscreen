#define _GNU_SOURCE
#include <assert.h>
#include <stdio.h>
#include <unistd.h>
#include <stdatomic.h>
#include "../deploy-usb/payload/sender-queue-v35.h"
static pthread_mutex_t block_lock=PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t block_cond=PTHREAD_COND_INITIALIZER;
static int blocked,release_worker,block_next;
static _Atomic unsigned delivered,resets,configs,bad_reference;
static int need_reference;
static void config_cb(const uint8_t *p,size_t n){assert(n>=7 && p[0]==1);configs++;}
static void reset_cb(void){need_reference=1;resets++;}
static int frame_cb(const uint8_t *p,size_t n,uint64_t stamp){
 (void)stamp;assert(n>=6);
 pthread_mutex_lock(&block_lock);
 if(block_next){block_next=0;blocked=1;pthread_cond_broadcast(&block_cond);while(!release_worker)pthread_cond_wait(&block_cond,&block_lock);}
 pthread_mutex_unlock(&block_lock);
 int idr=(p[4]&31)==5;if(need_reference&&!idr)bad_reference++;if(idr)need_reference=0;
 delivered++;return 0;
}
static void start(int block){
 delivered=resets=configs=bad_reference=0;need_reference=1;
 pthread_mutex_lock(&block_lock);blocked=release_worker=0;block_next=block;pthread_mutex_unlock(&block_lock);
 assert(stream_queue_start((StreamCallbacks){config_cb,frame_cb,reset_cb,NULL})==0);
 uint8_t *p=malloc(7);memcpy(p,(uint8_t[]){1,100,0,31,255,225,0},7);assert(stream_queue_submit(&p,7,0,1)==0&&!p);
}
static int frame(int idr,size_t size){
 uint8_t *p=malloc(size);assert(p);memset(p,0x55,size);uint32_t n=(uint32_t)size-4;
 p[0]=n>>24;p[1]=n>>16;p[2]=n>>8;p[3]=n;p[4]=idr?0x65:0x41;
 int rc=stream_queue_submit(&p,size,1,0);int accepted=p==NULL;free(p);assert(rc==0);return accepted;
}
static void wait_block(void){
 for(int i=0;i<2000;i++){pthread_mutex_lock(&block_lock);int b=blocked;pthread_mutex_unlock(&block_lock);if(b)return;usleep(1000);}assert(!"worker did not block");
}
static void release(void){pthread_mutex_lock(&block_lock);release_worker=1;pthread_cond_broadcast(&block_cond);pthread_mutex_unlock(&block_lock);}
static void wait_delivered(unsigned n){for(int i=0;i<2000&&delivered<n;i++)usleep(1000);assert(delivered>=n);}
int main(void){
 start(1);assert(frame(1,6));wait_block();
 uint64_t begin=stream_queue_now();for(unsigned i=0;i<200;i++)frame(0,6);
 assert(stream_queue_now()-begin<100000);StreamQueueStats s;stream_queue_stats(&s);
 assert(s.overflows && s.max_items<=STREAM_QUEUE_ITEMS && s.max_bytes<=STREAM_QUEUE_BYTES);
 assert(frame(1,6));release();wait_delivered(2);stream_queue_stop();stream_queue_stats(&s);
 assert(!s.live_bytes&&!s.live_items&&!bad_reference&&resets);
 puts("PASS: producer progresses during blocked output; overflow bounded; reset requires fresh IDR; all buffers released");
 start(1);assert(frame(1,4*1024*1024));wait_block();assert(frame(0,4*1024*1024));assert(!frame(0,4*1024*1024));
 stream_queue_stats(&s);assert(s.overflows&&s.max_bytes<=STREAM_QUEUE_BYTES);release();stream_queue_stop();
 puts("PASS: memory limit includes in-flight payload, not just waiting frames");
 start(1);assert(frame(1,6));wait_block();assert(frame(0,6));usleep(300000);release();
 for(int i=0;i<2000;i++){stream_queue_stats(&s);if(s.stale)break;usleep(1000);}assert(s.stale);assert(frame(1,6));wait_delivered(2);stream_queue_stop();assert(!bad_reference);
 puts("PASS: stale backlog discarded as a sequence; no dependent pictures after reset");
 for(int i=0;i<20;i++){start(0);stream_queue_stop();stream_queue_stats(&s);assert(!s.live_items&&!s.live_bytes);}
 puts("PASS: repeated start/stop discards queued work and leaves no worker/buffer behind");return 0;
}
