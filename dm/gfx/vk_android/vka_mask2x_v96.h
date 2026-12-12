// V96: pixel-centred 2x bounded Catmull-Rom for linear coverage masks.
// Clamp each 1-D result to the two enclosing samples: no ringing overshoot.
// Integer quarter-phase weights, deterministic, no floating-point dependency.
#pragma once
#include <stdint.h>
#include <stddef.h>
static inline uint8_t v96_cubic(uint8_t a,uint8_t b,uint8_t c,uint8_t d,int phase) {
    int v=phase ? (-3*a+29*b+111*c-9*d) : (-9*a+111*b+29*c-3*d);
    int lo=b<c?b:c, hi=b>c?b:c;
    v=(v+64)/128;
    return (uint8_t)(v<lo?lo:v>hi?hi:v);
}
static inline unsigned v96_edge(int x,unsigned n) {
    return x<0?0:(unsigned)x>=n?n-1:(unsigned)x;
}
// Caller supplies nonoverlapping buffers: src=w*h, tmp=2*w*h, dst=4*w*h.
static void v96_mask2x(const uint8_t *src,uint8_t *tmp,uint8_t *dst,unsigned w,unsigned h) {
    unsigned ow=2*w;
    for(unsigned y=0;y<h;y++) {
        const uint8_t *row=src+(size_t)y*w;
        for(unsigned x=0;x<ow;x++) {
            int i=(int)(x/2)-(x%2==0);
            tmp[(size_t)y*ow+x]=v96_cubic(row[v96_edge(i-1,w)],row[v96_edge(i,w)],
                row[v96_edge(i+1,w)],row[v96_edge(i+2,w)],x%2==0);
        }
    }
    for(unsigned y=0;y<2*h;y++) {
        int i=(int)(y/2)-(y%2==0);
        const uint8_t *a=tmp+(size_t)v96_edge(i-1,h)*ow;
        const uint8_t *b=tmp+(size_t)v96_edge(i,h)*ow;
        const uint8_t *c=tmp+(size_t)v96_edge(i+1,h)*ow;
        const uint8_t *d=tmp+(size_t)v96_edge(i+2,h)*ow;
        for(unsigned x=0;x<ow;x++) dst[(size_t)y*ow+x]=v96_cubic(a[x],b[x],c[x],d[x],y%2==0);
    }
}
