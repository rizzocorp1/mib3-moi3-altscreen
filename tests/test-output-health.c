#include <assert.h>
#include <stdio.h>
#include "../deploy-usb/payload/output-health-v34.h"
int main(void){
 output_health h={0};output_health_window w;
 output_health_begin(&h,1000000,67454,0,1100000);
 output_health_packet(&h,1000000);output_health_packet(&h,1034108);
 output_health_end(&h,1075486,0);
 output_health_begin(&h,1100000,20000,1,1200000);
 output_health_packet(&h,1100000);output_health_end(&h,1205000,1);
 assert(!output_health_take(&h,1999999,&w));
 assert(output_health_take(&h,2000000,&w));
 assert(w.pictures==2 && w.completed==1 && w.failed==1 && w.idrs==1);
 assert(w.packets==3 && w.max_packet_gap_us==65892 && w.max_input_gap_us==100000);
 assert(w.max_picture_us==105000 && w.max_bytes==67454);
 assert(w.late_completions==1 && w.max_completion_late_us==5000);
 /* Preserve a packet gap spanning two summary windows. */
 output_health_begin(&h,2100000,10,0,2200000);output_health_packet(&h,2100000);
 assert(!output_health_take(&h,3100000,&w));output_health_end(&h,2150000,1);
 assert(output_health_take(&h,3100000,&w));assert(w.max_packet_gap_us==1000000);
 output_health_begin(&h,3200000,1,0,3300000);output_health_packet(&h,2000000);
 output_health_end(&h,3100000,0);assert(output_health_take(&h,4200000,&w));
 assert(w.clock_backwards==2 && w.failed==1);
 puts("PASS: bounded output timing summaries capture partial failures, late completions, inter-window gaps and backwards clocks");return 0;
}
