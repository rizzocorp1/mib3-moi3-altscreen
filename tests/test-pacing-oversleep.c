#define _GNU_SOURCE
#include <assert.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <sys/socket.h>
#include <errno.h>
static uint64_t fake_us=10000000,extra_us;
static unsigned sent;
static int fake_clock(clockid_t id,struct timespec *t){(void)id;t->tv_sec=fake_us/1000000;t->tv_nsec=(fake_us%1000000)*1000;return 0;}
static int fake_sleep(const struct timespec *t,struct timespec *unused){(void)unused;fake_us+=(uint64_t)t->tv_sec*1000000+t->tv_nsec/1000+extra_us;return 0;}
static ssize_t fake_send(int fd,const void *p,size_t n,int flags,const struct sockaddr *to,socklen_t length){(void)fd;(void)p;(void)flags;(void)to;(void)length;sent++;return n;}
#define clock_gettime fake_clock
#define nanosleep fake_sleep
#define sendto fake_send
#define g_packet_pacer baseline_pacer
#define packet_pacer_now baseline_now
#define packet_pacer_reset baseline_reset
#define packet_pacer_begin baseline_begin
#define packet_pacer_wait baseline_wait
#include "v31-baseline/packet-pacer-v31.h"
#undef g_packet_pacer
#undef packet_pacer_now
#undef packet_pacer_reset
#undef packet_pacer_begin
#undef packet_pacer_wait
#define ALTSCREEN_TEST
#include "../deploy-usb/payload/altscreen_handler.c"
int main(void){
 extra_us=10000;baseline_reset();assert(baseline_begin()==0);
 unsigned accepted=0;while(accepted<62 && baseline_wait(1140)==0)accepted++;
 assert(accepted>0 && accepted<62 && baseline_pacer.aborts==1);
 printf("REPRODUCED: baseline aborts partial picture after %u packets under repeated 10ms simulated oversleep\n",accepted);
 extra_us=0;g_rtp_sock=99;g_sps_pps_len=12;
 memcpy(g_sps_pps_buf,"\0\0\0\1\x67\x42\0\x1f\0\0\0\1",12);
 uint8_t idr[]={0,0,0,2,0x65,0xaa};g_wait_output_idr=1;
 assert(emit_h264_frame(idr,sizeof(idr),1000000)==0);
 packet_pacer_reset();extra_us=10000;sent=0;
 size_t size=67454;uint8_t *picture=malloc(size);assert(picture);memset(picture,0x55,size);
 uint32_t n=(uint32_t)size-4;picture[0]=n>>24;picture[1]=n>>16;picture[2]=n>>8;picture[3]=n;picture[4]=0x41;
 assert(emit_h264_frame(picture,size,1033333)==-1);
 assert(g_total_frames_sent==1 && g_wait_output_idr && g_packet_pacer.aborts==1 && sent<60);
 printf("PASS: V35 preserves baseline recovery for pathological repeated sleeps; partial %zu-byte picture, %u datagrams\n",size,sent);
 free(picture);g_rtp_sock=-1;return 0;
}
