// Bound reads of one vertex uniform block in the final Vulkan module.
// No SPIR-V edits. Unknown layouts, pointer uses or indices keep the full range.
#pragma once
#include <stdint.h>
#include <stdlib.h>

typedef struct {
    uint32_t type, value, max, binding;
    unsigned char i32, scalar, vec4, array, stride, block, offset0, structure;
    unsigned char set0, bound, constant, known, chain;
} reach97_id;

static inline uint32_t reach97_max(const reach97_id *v) {
    return v->known ? v->max : UINT32_MAX;
}

// Unsigned upper bounds for 32-bit index expressions. Ignore specialization
// defaults. No narrowing on overflow, arithmetic right shift or signed modulo.
static inline void reach97_math(reach97_id *r, unsigned op, const reach97_id *a, const reach97_id *b) {
    uint64_t x=reach97_max(a), y=reach97_max(b), z=UINT64_MAX;
    if (op==199) z=x<y?x:y;                         // BitwiseAnd
    if (op==194 && b->constant && y<32) z=x>>y;   // ShiftRightLogical
    if (op==137 && b->constant && y) z=y-1;       // UMod
    if (op==128) z=x+y;                            // IAdd
    if (op==132) z=x*y;                            // IMul
    if (z<UINT32_MAX) { r->known=1; r->max=(uint32_t)z; }
}

enum { R97_NONE, R97_LAYOUT, R97_DYNAMIC, R97_POINTER, R97_FULL, R97_OK };
static inline unsigned reach97_scan(const uint32_t *w, size_t n, unsigned binding, unsigned *reason) {
    *reason=R97_LAYOUT;
    if (!w || n<5 || n>(1u<<22) || w[0]!=0x07230203 || !w[3] || w[3]>(1u<<18)) return 0;
    uint32_t lim=w[3], var=0, high=0;
    size_t body=0;
    reach97_id *t=calloc(lim,sizeof *t);
    if (!t) return 0;
    for (size_t i=5;i<n;) {
        const uint32_t *p=w+i;
        unsigned op=*p&65535, len=*p>>16;
        if (!len || len>n-i || op==73 || op==74 || op==75 || op==332 || op==5632) goto done;
        if (op==54 && !body) body=i;
        if (op==71 && len>=3 && p[1]<lim) {
            reach97_id *r=t+p[1];
            if (p[2]==2 && len==3) r->block=1;
            if (p[2]==6 && len==4 && p[3]==16) r->stride=1;
            if (p[2]==34 && len==4 && !p[3]) r->set0=1;
            if (p[2]==33 && len==4) { r->bound=1; r->binding=p[3]; }
        }
        if (op==72 && len==5 && p[1]<lim && !p[2] && p[3]==35 && !p[4]) t[p[1]].offset0=1;
        if (len>=3 && p[1]<lim) {
            reach97_id *r=t+p[1];
            if (op==21 && len==4 && p[2]==32) r->i32=r->scalar=1;
            if (op==22 && len==3 && p[2]==32) r->scalar=1;
            if (op==23 && len==4 && p[2]<lim && t[p[2]].scalar && p[3]==4) r->vec4=1;
            if (op==28 && len==4 && p[2]<lim && t[p[2]].vec4 && p[3]<lim &&
                t[p[3]].constant && t[p[3]].value==4096 && r->stride) r->array=1;
            if (op==30 && len==3 && p[2]<lim && t[p[2]].array && r->block && r->offset0) r->structure=1;
            if (op==32 && len==4 && p[2]==2 && p[3]<lim) r->type=p[3]; // Uniform
            if (op==43 && len==4 && r->i32 && p[2]<lim) {
                t[p[2]].known=t[p[2]].constant=1;
                t[p[2]].max=t[p[2]].value=p[3];
            }
            if (op==59 && len>=4 && p[2]<lim && t[p[2]].set0 && t[p[2]].bound && t[p[2]].binding==binding) {
                if (var || len!=4 || p[3]!=2 || !t[r->type].structure) goto done;
                var=p[2];
            }
            if (body && len==5 && r->i32 && p[2]<lim && p[3]<lim && p[4]<lim)
                reach97_math(t+p[2],op,t+p[3],t+p[4]);
        }
        i+=len;
    }
    if (!body || !var) goto done;
    *reason=R97_POINTER;
    for (size_t i=body;i<n;i+=w[i]>>16) {
        const uint32_t *p=w+i;
        unsigned op=*p&65535, len=*p>>16;
        for (unsigned j=1;j<len;j++) if (p[j]==var) {
            if ((op!=65 && op!=66) || j!=3 || (len!=6 && len!=7) || p[2]>=lim ||
                p[4]>=lim || !t[p[4]].constant || t[p[4]].value || p[5]>=lim) goto done;
            if (len==7 && (p[6]>=lim || reach97_max(t+p[6])>3)) { *reason=R97_DYNAMIC; goto done; }
            uint32_t index=reach97_max(t+p[5]);
            if (index>=4096) { *reason=R97_DYNAMIC; goto done; }
            t[p[2]].chain=1;
            if (index+1>high) high=index+1;
        }
    }
    // A derived pointer must feed only loads. Scan all functions, including
    // forward references. A literal matching a pointer can only veto a trim.
    for (size_t i=body;i<n;i+=w[i]>>16) {
        const uint32_t *p=w+i;
        unsigned op=*p&65535, len=*p>>16;
        for (unsigned j=1;j<len;j++) if (p[j]<lim && t[p[j]].chain) {
            if (j==2 && (op==65 || op==66)) continue;
            if (j==3 && op==61) continue;
            goto done;
        }
    }
    if (!high) goto done;
    high=(high*16+255u)&~255u;
    *reason=high<65536 ? R97_OK : R97_FULL;
done:
    free(t);
    return *reason==R97_OK ? high : 0;
}
