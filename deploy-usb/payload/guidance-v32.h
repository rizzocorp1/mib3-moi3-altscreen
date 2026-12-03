/* MU0841 imports this C ABI from libiAP2AppFramework-3.0.so.
 * Static validation: two pointer arguments, signed32 status return.
 * The opted-in V32 CarPlay process omits its phone route-guidance subscription
 * from a fresh connection. Built-in VW nav runs in other processes unchanged.
 * No proprietary argument contents, identifiers or route data are read. */
typedef int32_t (*guidance_start_fn)(const void *,const void *);
static guidance_start_fn s_guidance_start;
static unsigned g_guidance_suppressed;
int32_t iAp2AppStartRouteGuidance(const void *connection,const void *parameters){
    if(connection && parameters){
        pthread_mutex_lock(&g_crypto_lock);unsigned count=++g_guidance_suppressed;pthread_mutex_unlock(&g_crypto_lock);
        log_msg("GUIDANCE","Phone route-guidance subscription suppressed for opted-in V32 CarPlay session; request=%u",count);
        return 0;
    }
    if(!s_guidance_start)s_guidance_start=(guidance_start_fn)dlsym(RTLD_NEXT,"iAp2AppStartRouteGuidance");
    return s_guidance_start?s_guidance_start(connection,parameters):-1;
}
