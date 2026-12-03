/* Receiver-thread-only, bounded metadata; no file IO, allocations or clock calls.
 * Caller supplies monotonic times already observed by the sender. One aggregate
 * per second can be logged without retaining video, coordinates or route data.
 * This prototype is not yet integrated into the vehicle handler. */
#ifndef OUTPUT_HEALTH_PROTOTYPE_H
#define OUTPUT_HEALTH_PROTOTYPE_H
#include <stdint.h>
#include <string.h>
typedef struct {
    uint64_t pictures, completed, failed, idrs, packets, late_completions;
    uint64_t max_picture_us, max_packet_gap_us, max_input_gap_us, max_bytes;
    uint64_t max_completion_late_us, clock_backwards;
} output_health_window;
typedef struct {
    output_health_window window;
    uint64_t window_start, last_input, last_packet, picture_start, deadline;
    int started, have_input, have_packet, have_picture;
} output_health;
static void output_health_begin(output_health *h,uint64_t now,uint64_t bytes,int idr,uint64_t deadline){
    if(!h->started){h->window_start=now;h->started=1;}
    if(h->have_input){
        if(now<h->last_input)h->window.clock_backwards++;
        else if(now-h->last_input>h->window.max_input_gap_us)h->window.max_input_gap_us=now-h->last_input;
    }
    h->last_input=now;h->have_input=1;h->picture_start=now;h->deadline=deadline;h->have_picture=1;
    h->window.pictures++;if(idr)h->window.idrs++;
    if(bytes>h->window.max_bytes)h->window.max_bytes=bytes;
}
static void output_health_packet(output_health *h,uint64_t now){
    if(h->have_packet){
        if(now<h->last_packet)h->window.clock_backwards++;
        else if(now-h->last_packet>h->window.max_packet_gap_us)h->window.max_packet_gap_us=now-h->last_packet;
    }
    h->last_packet=now;h->have_packet=1;h->window.packets++;
}
static void output_health_end(output_health *h,uint64_t now,int success){
    if(!h->have_picture)return;
    if(success)h->window.completed++;else h->window.failed++;
    if(now<h->picture_start)h->window.clock_backwards++;
    else if(now-h->picture_start>h->window.max_picture_us)h->window.max_picture_us=now-h->picture_start;
    if(success && now>h->deadline){
        h->window.late_completions++;
        if(now-h->deadline>h->window.max_completion_late_us)h->window.max_completion_late_us=now-h->deadline;
    }
    h->have_picture=0;
}
static int output_health_take(output_health *h,uint64_t now,output_health_window *out){
    /* Never split an in-progress picture across summary boundaries. */
    if(!h->started || h->have_picture || now<h->window_start || now-h->window_start<1000000)return 0;
    *out=h->window;memset(&h->window,0,sizeof(h->window));h->window_start=now;return 1;
}
#endif
