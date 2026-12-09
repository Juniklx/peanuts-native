// FG-V9: bounded pairwise temporal resampling, not an asynchronous output thread.
// Input timestamps are guest present reservation times, not simulation timestamps.
#pragma once
#include "vka_fg_phase.h"
enum { VKFG_RS_PREVIOUS = 6, VKFG_RS_CURRENT = 7 };
typedef struct { uint64_t prev, next, period; unsigned slots; } vkfg_rs;
typedef struct { unsigned n, slot[2]; double alpha[2], error_ns[2]; } vkfg_rs_plan;
static inline void vkfg_rs_reset(vkfg_rs *s) { *s = (vkfg_rs){0}; }
// Choose nearest immutable phase, including exact previous/current endpoints.
static inline unsigned vkfg_rs_pick(double a) {
    const unsigned candidates[] = {0,1,2,3,5,VKFG_RS_PREVIOUS,VKFG_RS_CURRENT};
    unsigned slot = 0; double best = fabs(a - .5);
    for (unsigned i=1; i<sizeof candidates/sizeof candidates[0]; i++) {
        unsigned k=candidates[i];
        double v=k==VKFG_RS_PREVIOUS?0:k==VKFG_RS_CURRENT?1:vkfg_phase_alpha(k);
        double e=fabs(a-v);
        if(e+1e-9<best){best=e;slot=k;}
    }
    return slot;
}
static inline vkfg_rs_plan vkfg_rs_step(vkfg_rs *s, uint64_t now, double hold, unsigned slots, int ready) {
    vkfg_rs_plan o={0};
    if(!ready || !now || !slots || !isfinite(hold) || hold<.010 || hold>.025) {
        vkfg_rs_reset(s); return o;
    }
    uint64_t step=(uint64_t)(hold*1e9+.5), prev=s->prev;
    if(!prev || now<=prev || s->slots!=slots || !s->period ||
       fabs((double)step-(double)s->period)>.02*s->period ||
       now-prev < .75*step || now-prev > 2.25*step) goto anchor;
    uint64_t next=s->next;
    if(next<=prev) goto anchor;
    while(next<=now || next-now<=1000) {
        if(o.n==2) goto anchor;
        unsigned i=o.n++;
        double a=next>=now?1.0:(double)(next-prev)/(double)(now-prev);
        o.alpha[i]=a; o.slot[i]=vkfg_rs_pick(a);
        double q=o.slot[i]==VKFG_RS_PREVIOUS?0:o.slot[i]==VKFG_RS_CURRENT?1:vkfg_phase_alpha(o.slot[i]);
        o.error_ns[i]=fabs(q-a)*(now-prev);
        next+=step;
    }
    // At least one output per guest ticket. Never acknowledge a real input
    // without a submitted display image; reanchor on unusually short input.
    if(!o.n) goto anchor;
    // Endpoint duplication or non-increasing sample position is not useful.
    if(o.n==2 && (o.slot[0]==o.slot[1] || o.slot[0]==VKFG_RS_CURRENT || o.slot[1]==VKFG_RS_PREVIOUS)) goto anchor;
    *s=(vkfg_rs){now,next,step,slots};
    return o;
anchor:
    *s=(vkfg_rs){now,now+step,step,slots};
    return (vkfg_rs_plan){0};
}
