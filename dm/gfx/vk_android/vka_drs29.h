#pragma once
#include "vka_botw_scale29.h"

// One vote per qualifying pass. Report the dominant scene extent, then
// only the HDR array with the corresponding guest size from the SAME frame.
typedef struct { uint32_t w, h, count, fallback; } vk29_vote;
typedef struct { vk29_vote scene[5], half[5]; } vk29_samples;
typedef struct { uint32_t guest, w, h, hw, hh, fallback; } vk29_result;
typedef struct {
    vk29_samples samples;
    vk29_result last;
    uint64_t frame, first;
    uint32_t changes, events, seen, absent, forced, native, scaled, other;
    int active;
} vk29_trace;
typedef struct {
    uint64_t frame, first;
    vk29_result result;
    uint32_t changes, absent, forced, seen, native, scaled, other;
    int summary;
} vk29_event;

static inline void vk29_add(vk29_samples *s, int half, uint32_t guest, uint32_t w, uint32_t h, int forced) {
    if (guest < 1280 || guest > 1600 || guest % 80 || !w || !h) return;
    unsigned i = (guest - 1280) / 80;
    vk29_vote *v = half ? &s->half[i] : &s->scene[i];
    v->w = w; v->h = h; v->count++;
    if (forced) v->fallback++;
}
static inline vk29_result vk29_select(const vk29_samples *s) {
    unsigned best = 0;
    for (unsigned i=1; i<5; i++)
        if (s->scene[i].count > s->scene[best].count) best=i;
    const vk29_vote *a=&s->scene[best], *b=&s->half[best];
    if (!a->count) return (vk29_result){0};
    return (vk29_result){1280+80*best, a->w, a->h, b->w, b->h, a->fallback+b->fallback};
}
// Replay thread only. Finalize the preceding frame on the next pass opening.
// At most four events plus one summary per 30 observed frames.
static inline int vk29_begin(vk29_trace *t, uint64_t frame, vk29_event *e, unsigned q) {
    if (!t->active || frame < t->frame) {
        *t=(vk29_trace){.frame=frame,.first=frame,.active=1};
        return 0;
    }
    if (frame == t->frame) return 0;
    vk29_result r=vk29_select(&t->samples);
    int valid = r.guest != 0;
    int change = valid && (r.guest!=t->last.guest || r.w!=t->last.w || r.h!=t->last.h ||
                           r.hw!=t->last.hw || r.hh!=t->last.hh);
    if (change && t->last.guest && r.guest!=t->last.guest) t->changes++;
    if (valid) {
        unsigned h=r.guest*9/16;
        if (r.w==r.guest && r.h==h) t->native++;
        else if (r.w==r.guest*q/4 && r.h==h*q/4) t->scaled++;
        else t->other++;
        t->last=r;
    }
    else t->absent++;
    t->forced += r.fallback;
    int summary = ++t->seen == 30;
    int emit = summary || (change && t->events < 4);
    if (emit) {
        *e=(vk29_event){t->frame, t->first, r, t->changes, t->absent, t->forced, t->seen, t->native, t->scaled, t->other, summary};
        t->events++;
    }
    if (summary) {
        t->first=frame;
        t->native=t->scaled=t->other=0;
        t->seen=t->changes=t->events=t->absent=t->forced=0;
    }
    t->samples=(vk29_samples){0};
    t->frame=frame;
    return emit;
}
