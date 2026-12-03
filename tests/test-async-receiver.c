#define _GNU_SOURCE
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <pthread.h>
#include <unistd.h>
static uint8_t captured[4*1024*1024];static size_t captured_bytes;
static pthread_mutex_t block_lock=PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t block_cond=PTHREAD_COND_INITIALIZER;
static int block_send,send_blocked,release_send;
static ssize_t test_send(int fd,const void *buffer,size_t size,int flags,const struct sockaddr *to,socklen_t length){
 (void)fd;(void)flags;(void)to;(void)length;
 pthread_mutex_lock(&block_lock);
 if(block_send){send_blocked=1;pthread_cond_broadcast(&block_cond);while(!release_send)pthread_cond_wait(&block_cond,&block_lock);block_send=0;}
 pthread_mutex_unlock(&block_lock);
 assert(size==1140 && captured_bytes+size-12<=sizeof(captured));
 memcpy(captured+captured_bytes,(const uint8_t*)buffer+12,size-12);captured_bytes+=size-12;return size;
}
#define sendto test_send
#define ALTSCREEN_TEST
#define ALTSCREEN_TEST_ASYNC
#include "../deploy-usb/payload/altscreen_handler.c"
static int32_t plaintext_test_crypto(void *ctx,const void *src,size_t n,void *dst){(void)ctx;if(src!=dst)memcpy(dst,src,n);return 0;}
static void send_all(int fd,const void *p,size_t n){while(n){ssize_t got=write(fd,p,n);assert(got>0);p=(const uint8_t*)p+got;n-=(size_t)got;}}
static void message(int fd,int kind,const uint8_t *p,size_t n){AirPlayScreenHeaderCompat h={.bodySize=(uint32_t)n,.opcode=(uint8_t)kind};send_all(fd,&h,sizeof(h));send_all(fd,p,n);}
static void wait_completed(uint64_t count){StreamQueueStats q;for(int i=0;i<6000;i++){stream_queue_stats(&q);if(q.completed>=count)return;usleep(1000);}assert(!"sender did not complete fixture");}
int main(int argc,char **argv){
 g_rtp_sock=99;
 if(argc==4 && !strcmp(argv[1],"--avcc-fixture")){
  FILE *in=fopen(argv[2],"rb");assert(in);uint32_t n;assert(fread(&n,4,1,in)==1&&n<=512);uint8_t *config=malloc(n);assert(config&&fread(config,1,n,in)==n);
  assert(sender_start()==0);assert(stream_queue_submit(&config,n,0,1)==0&&!config);
  unsigned count=0;
  while(fread(&n,4,1,in)==1){
   if(count && !(count%2))usleep(80000); /* Independent receiver: jittered two-picture arrivals. */
   assert(n&&n<1024*1024);uint8_t *p=malloc(n);assert(p&&fread(p,1,n,in)==n);
   g_received_frames++;g_authenticated_frames++;
   assert(stream_queue_submit(&p,n,1000000+(uint64_t)count*40000,0)==0&&!p);count++;
  }
  assert(feof(in)&&!ferror(in)&&count==60);fclose(in);wait_completed(count+1);stream_queue_stop();
  StreamQueueStats q;stream_queue_stats(&q);assert(!q.failures&&!q.overflows&&!q.stale&&!q.live_bytes&&g_total_frames_sent==60);
  FILE *out=fopen(argv[3],"wb");assert(out&&fwrite(captured,1,captured_bytes,out)==captured_bytes);fclose(out);
  puts("PASS: independent worker preserves all60 dependent pictures with jittered input, unchanged AVC conversion and TS output");return 0;
 }
 uint8_t config[]={1,66,0,30,255,225,0,2,0x67,0x42,1,0,2,0x68,0xce};
 uint8_t idr[]={0,0,0,2,0x65,0xaa},pframe[]={0,0,0,2,0x41,0xaa};
 int listener=socket(AF_INET,SOCK_STREAM,0);assert(listener>=0);struct sockaddr_in address={.sin_family=AF_INET,.sin_addr.s_addr=htonl(INADDR_LOOPBACK)};
 assert(bind(listener,(struct sockaddr*)&address,sizeof(address))==0&&listen(listener,1)==0);socklen_t length=sizeof(address);assert(getsockname(listener,(struct sockaddr*)&address,&length)==0);
 g_alt_listen_fd=listener;g_alt_listen_port=ntohs(address.sin_port);g_alt_aes_valid=1;s_AES_CTR_Update=plaintext_test_crypto;g_alt_thread_running=1;
 pthread_t receiver;block_send=1;assert(pthread_create(&receiver,NULL,alt_receiver_thread,(void*)(intptr_t)listener)==0);
 int client=socket(AF_INET,SOCK_STREAM,0);assert(client>=0&&connect(client,(struct sockaddr*)&address,sizeof(address))==0);
 message(client,K_SCREEN_VIDEO_CONFIG,config,sizeof(config));message(client,K_SCREEN_VIDEO_FRAME,idr,sizeof(idr));
 for(int i=0;i<2000;i++){pthread_mutex_lock(&block_lock);int ready=send_blocked;pthread_mutex_unlock(&block_lock);if(ready)break;usleep(1000);}assert(send_blocked);
 uint64_t began=stream_queue_now();for(int i=0;i<64;i++)message(client,K_SCREEN_VIDEO_FRAME,pframe,sizeof(pframe));
 for(int i=0;i<100&&g_received_frames<65;i++)usleep(1000);
 int drained=g_received_frames==65;uint64_t elapsed=stream_queue_now()-began;
 pthread_mutex_lock(&block_lock);release_send=1;pthread_cond_broadcast(&block_cond);pthread_mutex_unlock(&block_lock);
 assert(drained&&elapsed<100000);wait_completed(66);shutdown(client,SHUT_RDWR);close(client);assert(pthread_join(receiver,NULL)==0);close(listener);
 StreamQueueStats q;stream_queue_stats(&q);assert(!q.live_bytes&&!q.live_items&&!g_stream_queue.created&&g_rtp_sock==-1);
 printf("PASS: actual TCP receiver decrypted/queued64 more pictures during blocked sender in%llu us; sender joined and socket released on disconnect\n",(unsigned long long)elapsed);
 return 0;
}
