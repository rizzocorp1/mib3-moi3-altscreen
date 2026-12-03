#define _GNU_SOURCE
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <sys/socket.h>
static uint64_t fake_us=10000000,extra;static uint8_t wire[300000];static size_t used;static unsigned sends;
static int probe_clock(clockid_t id,struct timespec *t){(void)id;t->tv_sec=fake_us/1000000;t->tv_nsec=(fake_us%1000000)*1000;return 0;}
static int probe_sleep(const struct timespec *t,struct timespec *unused){(void)unused;uint64_t ask=(uint64_t)t->tv_sec*1000000+t->tv_nsec/1000;fake_us+=ask+(ask<2000?extra:0);return 0;}
static ssize_t probe_send(int f,const void *b,size_t n,int flags,const struct sockaddr *a,socklen_t l){(void)f;(void)flags;(void)a;(void)l;assert(n==1140 && used+n-12<=sizeof(wire));memcpy(wire+used,(const uint8_t*)b+12,n-12);used+=n-12;sends++;return n;}
#define ALTSCREEN_TEST
#define clock_gettime probe_clock
#define nanosleep probe_sleep
#define sendto probe_send
#include "../deploy-usb/payload/altscreen_handler.c"
static void reset(void){g_rtp_sock=99;g_rtp_owned=0;g_rtp_ts_in_buf=0;g_output_failed=0;g_wait_output_idr=1;g_video_discontinuity=1;g_total_frames_sent=0;g_nal_length_bytes=4;g_sps_pps_len=12;memcpy(g_sps_pps_buf,"\0\0\0\1\x67\x42\0\x1f\0\0\0\1",12);packet_pacer_reset();transport_clock_reset(&g_transport_clock);fake_us=10000000;extra=0;used=0;sends=0;}
int main(void){
 uint8_t idr[]={0,0,0,2,0x65,0xaa},small[]={0,0,0,2,0x41,0xbb};size_t n=112371;uint8_t *frame=malloc(n);assert(frame);memset(frame,0x55,n);uint32_t z=n-4;frame[0]=z>>24;frame[1]=z>>16;frame[2]=z>>8;frame[3]=z;frame[4]=0x41;
 for(unsigned delay=3000;delay<=5000;delay+=2000){
  reset();assert(emit_h264_frame(idr,sizeof(idr),1000000)==0);used=0;sends=0;extra=delay;
  assert(emit_h264_frame(frame,n,1033333)==0 && g_total_frames_sent==2 && !g_wait_output_idr && !g_packet_pacer.aborts);
  uint8_t payload[120000];size_t pn=0;for(size_t i=0;i<used;i+=188){uint8_t *t=wire+i;unsigned pid=((t[1]&31)<<8)|t[2];if(pid!=17)continue;size_t off=4;if(t[3]&0x20)off+=1+t[4];assert(off<=188 && pn+188-off<=sizeof(payload));memcpy(payload+pn,t+off,188-off);pn+=188-off;}
  assert(pn==n+14 && !memcmp(payload+14,"\0\0\0\1",4) && !memcmp(payload+18,frame+4,n-4));
  assert(emit_h264_frame(small,sizeof(small),1066666)==0 && g_total_frames_sent==3 && !g_wait_output_idr && g_transport_clock.late_rebases==1);
  assert(g_packet_pacer.max_late_us==delay);
  printf("PASS: repeated%u-us packet-wake delays preserve112371-byte dependent picture and following P-frame, with no forced reference reset\n",delay);
 }
 reset();assert(emit_h264_frame(idr,sizeof(idr),1000000)==0);extra=200000;assert(emit_h264_frame(frame,n,1033333)==-1 && g_wait_output_idr && g_packet_pacer.aborts==1 && g_packet_pacer.max_late_us==200000);
 extra=0;assert(emit_h264_frame(small,sizeof(small),1066666)==0 && g_total_frames_sent==1);assert(emit_h264_frame(idr,sizeof(idr),1099999)==0 && g_total_frames_sent==2);
 puts("PASS: severe200ms packet stall remains bounded, is fully measured, and recovers only on IDR");
 reset();uint64_t pts,pcr,last;assert(transport_picture_time(&g_transport_clock,1000000,&pts,&pcr)==0 && pts-pcr==18000);last=pts;
 fake_us+=120000;assert(transport_picture_time(&g_transport_clock,1033333,&pts,&pcr)==0 && pts>last && pts-pcr==18000 && g_transport_clock.late_rebases==1);
 fake_us-=130000;assert(transport_picture_time(&g_transport_clock,1066666,&pts,&pcr)==-1);
 free(frame);g_rtp_sock=-1;puts("PASS: elastic boundary keeps PTS monotonic and200ms PCR lead; backwards clocks rejected");return 0;
}
