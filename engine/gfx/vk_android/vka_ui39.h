// FG-V39: reconstruct linear coverage at 4x directly from the decoded mask.
#pragma once
#include <stddef.h>
#include <stdint.h>

static inline unsigned ui39_edge(int i,unsigned n) {
    return i<0 ? 0u : (unsigned)i>=n ? n-1 : (unsigned)i;
}
static inline uint8_t ui39_bound(int v,int lo,int hi) {
    return (uint8_t)(v<lo ? lo : v>hi ? hi : v);
}
// Catmull-Rom at 1/8, 3/8, 5/8, 7/8. Limit each axis to the central pair.
static inline uint8_t ui39_cubic(int a,int b,int c,int d,unsigned phase) {
    // Zero tangents at extrema so isolated strokes keep their integrated coverage.
    if ((b-a)*(c-b)<=0) a=c;
    if ((c-b)*(d-c)<=0) d=b;
    int v;
    switch (phase) {
    case 0: v=-49*a+987*b+93*c-7*d; break;
    case 1: v=-75*a+745*b+399*c-45*d; break;
    case 2: v=-45*a+399*b+745*c-75*d; break;
    default:v=-7*a+93*b+987*c-49*d; break;
    }
    return ui39_bound((v+512)/1024,b<c?b:c,b>c?b:c);
}
// Local coverage detail, bounded to +/- 18 and the original neighbourhood.
// Preserve zero, full coverage, constant areas and local extrema exactly.
static inline uint8_t ui39_detail(int v,int a,int b,int c,int d) {
    int lo=a<b?a:b, hi=a>b?a:b;
    if(c<lo) lo=c;
    if(c>hi) hi=c;
    if(d<lo) lo=d;
    if(d>hi) hi=d;
    if(v<=lo || v>=hi) return (uint8_t)v;
    int delta=(4*v-a-b-c-d)/8;
    return ui39_bound(v+(delta<-18?-18:delta>18?18:delta),lo,hi);
}
// src, work and dst do not overlap. Work is 5*w*h bytes, dst is 16*w*h.
// Called only on cache misses for 256/512 x 1024 BC4 masks.
static void ui39_mask4x(const uint8_t *src,uint8_t *work,uint8_t *dst,unsigned w,unsigned h,int sharp) {
    uint8_t *tmp=work+(size_t)w*h;
    unsigned ow=4*w;
    if(sharp) {
        for(unsigned y=0;y<h;y++) for(unsigned x=0;x<w;x++) {
            size_t i=(size_t)y*w+x;
            work[i]=ui39_detail(src[i],src[x?i-1:i],src[x+1<w?i+1:i],
                src[y?i-w:i],src[y+1<h?i+w:i]);
        }
        src=work;
    }
    for(unsigned y=0;y<h;y++) {
        const uint8_t *s=src+(size_t)y*w;
        for(unsigned x=0;x<ow;x++) {
            int i=(int)((x+2)/4)-1;
            tmp[(size_t)y*ow+x]=ui39_cubic(s[ui39_edge(i-1,w)],s[ui39_edge(i,w)],
                s[ui39_edge(i+1,w)],s[ui39_edge(i+2,w)],(x+2)%4);
        }
    }
    for(unsigned y=0;y<4*h;y++) {
        int i=(int)((y+2)/4)-1;
        const uint8_t *a=tmp+(size_t)ui39_edge(i-1,h)*ow, *b=tmp+(size_t)ui39_edge(i,h)*ow;
        const uint8_t *c=tmp+(size_t)ui39_edge(i+1,h)*ow, *d=tmp+(size_t)ui39_edge(i+2,h)*ow;
        for(unsigned x=0;x<ow;x++)
            dst[(size_t)y*ow+x]=ui39_cubic(a[x],b[x],c[x],d[x],(y+2)%4);
    }
}
