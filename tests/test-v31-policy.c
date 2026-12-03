#define _GNU_SOURCE
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <errno.h>
static uint64_t fake_us,extra_us;
static int mock_clock(clockid_t id,struct timespec *t){(void)id;t->tv_sec=fake_us/1000000;t->tv_nsec=(fake_us%1000000)*1000;return 0;}
static int mock_sleep(const struct timespec *t,struct timespec *unused){(void)unused;fake_us+=(uint64_t)t->tv_sec*1000000+t->tv_nsec/1000+extra_us;return 0;}
#define clock_gettime mock_clock
#define nanosleep mock_sleep
#define g_packet_pacer old_pacer
#define packet_pacer_now old_now
#define packet_pacer_reset old_reset
#define packet_pacer_begin old_begin
#define packet_pacer_wait old_wait
#include "v31-baseline/packet-pacer-v31.h"
#undef g_packet_pacer
#undef packet_pacer_now
#undef packet_pacer_reset
#undef packet_pacer_begin
#undef packet_pacer_wait
#define g_packet_pacer new_pacer
#define packet_pacer_now new_now
#define packet_pacer_reset new_reset
#define packet_pacer_begin new_begin
#define packet_pacer_wait new_wait
#include "../deploy-usb/payload/packet-pacer-v33.h"
#define transport_clock_v31 old_clock
#define transport_clock_at old_at
#define transport_clock_now old_clock_now
#define transport_clock_reset old_clock_reset
#define transport_picture_reset old_picture_reset
#define transport_picture_time old_picture
#include "v31-baseline/transport-clock-v31.h"
#undef transport_clock_at
#undef transport_clock_now
#undef transport_clock_reset
#undef transport_picture_reset
#undef transport_picture_time
#define transport_clock_v33 new_clock
#define transport_clock_at new_at
#define transport_clock_now new_clock_now
#define transport_clock_reset new_clock_reset
#define transport_picture_reset new_picture_reset
#define transport_picture_time new_picture
#include "../deploy-usb/payload/transport-clock-v33.h"
int main(void){
 const unsigned delays[]={0,100,500,3000,10000,100000};
 for(unsigned n=0;n<sizeof(delays)/sizeof(delays[0]);n++){
  uint64_t stamps[100];unsigned accepted=0;fake_us=10000000;extra_us=delays[n];old_reset();assert(old_begin()==0);
  while(accepted<100 && old_wait(1140)==0){stamps[accepted++]=fake_us;}
  uint64_t elapsed=fake_us,aborts=old_pacer.aborts;fake_us=10000000;new_reset();assert(new_begin()==0);
  unsigned count=0;while(count<100 && new_wait(1140)==0){assert(count<accepted && stamps[count]==fake_us);count++;}
  assert(count==accepted && fake_us==elapsed && new_pacer.aborts==aborts);
  if(delays[n]==100000)assert(new_pacer.full_late_us==100000);
 }
 old_clock a;new_clock b;old_clock_reset(&a);new_clock_reset(&b);
 const uint64_t gaps[]={0,33000,33000,90000,100000,600000,33000};uint64_t old_results[7][4];
 extra_us=0;fake_us=10000000;
 for(unsigned i=0;i<7;i++){fake_us+=gaps[i];uint64_t pts=0,pcr=0;int rc=old_picture(&a,1000000+i*33333,&pts,&pcr);old_results[i][0]=(uint64_t)(int64_t)rc;old_results[i][1]=fake_us;old_results[i][2]=pts;old_results[i][3]=pcr;}
 fake_us=10000000;
 for(unsigned i=0;i<7;i++){fake_us+=gaps[i];uint64_t pts=0,pcr=0;int rc=new_picture(&b,1000000+i*33333,&pts,&pcr);assert((uint64_t)(int64_t)rc==old_results[i][0] && fake_us==old_results[i][1] && pts==old_results[i][2] && pcr==old_results[i][3]);}
 puts("PASS: V31/V33 pacer decisions, packet timings, deadlines, PTS/PCR and fault outcomes identical; full stall telemetry added only");return 0;
}
