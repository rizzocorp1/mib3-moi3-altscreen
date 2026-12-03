#define _GNU_SOURCE
#include <assert.h>
#define ALTSCREEN_TEST
#include "../deploy-usb/payload/altscreen_handler.c"
static int forwarded;
static int32_t fallback(const void *a,const void *b){assert(!a || !b);forwarded++;return -77;}
int main(void){
 s_guidance_start=fallback;int a=1,b=2;g_alt_thread_running=0;g_alt_session=NULL;
 assert(iAp2AppStartRouteGuidance(&a,&b)==0 && g_guidance_suppressed==1 && !forwarded);
 assert(!g_alt_thread_running && !g_alt_session && !g_received_frames);
 assert(iAp2AppStartRouteGuidance(&a,&b)==0 && g_guidance_suppressed==2 && !forwarded);
 assert(iAp2AppStartRouteGuidance(NULL,&b)==-77 && forwarded==1);
 assert(iAp2AppStartRouteGuidance(&a,NULL)==-77 && forwarded==2);
 assert(iAp2AppStartRouteGuidance(NULL,NULL)==-77 && forwarded==3);
 puts("PASS: valid fresh-session route-guidance subscriptions suppressed without reading argument structures; invalid inputs preserve native path; video state untouched");return 0;
}
