// BOTW 1.9.0, uking_terrain vertex variants observed in the manual captures.
// Replace only explicit, normalized 2D-array samples. Leave fetches, other
// bindings, other shaders and the original nearest Vulkan sampler intact.
#pragma once
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

static inline unsigned terrain32_mask(uint64_t key) {
    switch (key) {
    case UINT64_C(0x24547fd07e9978c8):
    case UINT64_C(0x6ecc2d6a182ad7dd):
    case UINT64_C(0xab575ca5417ee19d): return 3; // R16 on 1 AND RGBA16 on 2
    case UINT64_C(0x1b40ca8841a0640a):
    case UINT64_C(0x362679b14007e5cc):
    case UINT64_C(0x6d5424d607f6afae):
    case UINT64_C(0x95a2a63b3de792d6):
    case UINT64_C(0xbad9f141e2e5a821):
    case UINT64_C(0xbd4cf084c70dc6f9):
    case UINT64_C(0xc3f083a9abd06111):
    case UINT64_C(0xd3161d10c1b08baf):
    case UINT64_C(0xd5fba48d283e1c72):
    case UINT64_C(0xdd641f73bbe0a99b): return 1; // binding 2 can be RGBA8
    default: return 0;
    }
}

typedef struct {
    uint32_t *out;
    size_t count, cap;
    uint32_t next, glsl, f, half, one, zero, three, large, small;
} terrain32_builder;

static inline void t32_emit(terrain32_builder *b, unsigned op, const uint32_t *p, size_t n) {
    if (!b->cap || n+1 > b->cap-b->count) { b->cap=0; return; }
    b->out[b->count++]=(uint32_t)((n+1)<<16)|op;
    memcpy(b->out+b->count,p,n*sizeof *p);
    b->count+=n;
}
#define T32_EMIT(op,...) t32_emit(b,op,(const uint32_t[]){__VA_ARGS__},sizeof((const uint32_t[]){__VA_ARGS__})/sizeof(uint32_t))

static inline uint32_t t32_binary(terrain32_builder *b, unsigned op, uint32_t t, uint32_t x, uint32_t y) {
    uint32_t r=b->next++;
    T32_EMIT(op,t,r,x,y);
    return r;
}
static inline uint32_t t32_mix(terrain32_builder *b, uint32_t t, uint32_t a, uint32_t z, uint32_t u, uint32_t id) {
    uint32_t diff=t32_binary(b,131,t,z,a);  // OpFSub
    uint32_t step=t32_binary(b,142,t,diff,u); // OpVectorTimesScalar
    T32_EMIT(129,t,id,a,step); // OpFAdd
    return id;
}
// Four centre taps shared by the vertex consumer and the terrain preparation passes.
static inline void t32_bilerp(terrain32_builder *b, const uint32_t *p, uint32_t coord_type, uint32_t size, uint32_t lod) {
    uint32_t f=b->f;
    uint32_t pos[2][2], w[2], taps[4];
    for (unsigned axis=0; axis<2; axis++) {
        uint32_t u=b->next++;
        T32_EMIT(81,f,u,p[4],axis);
        uint32_t scaled=t32_binary(b,133,f,u,size);
        uint32_t centered=t32_binary(b,131,f,scaled,b->half);
        uint32_t base=b->next++;
        T32_EMIT(12,f,base,b->glsl,8,centered); // Floor
        w[axis]=t32_binary(b,131,f,centered,base);
        uint32_t first=t32_binary(b,129,f,base,b->half);
        uint32_t second=t32_binary(b,129,f,first,b->one);
        pos[axis][0]=t32_binary(b,136,f,first,size);
        pos[axis][1]=t32_binary(b,136,f,second,size);
    }
    for (unsigned i=0;i<4;i++) {
        uint32_t x=b->next++, xy=b->next++;
        T32_EMIT(82,coord_type,x,pos[0][i&1],p[4],0);
        T32_EMIT(82,coord_type,xy,pos[1][i>>1],x,1);
        taps[i]=b->next++;
        if (p[5]==2) { T32_EMIT(88,p[1],taps[i],p[3],xy,2,lod); }
        else { T32_EMIT(88,p[1],taps[i],p[3],xy,10,lod,p[7]); }
    }
    uint32_t lo=t32_mix(b,p[1],taps[0],taps[1],w[0],b->next++);
    uint32_t hi=t32_mix(b,p[1],taps[2],taps[3],w[0],b->next++);
    t32_mix(b,p[1],lo,hi,w[1],p[2]);
}

static inline void t32_sample(terrain32_builder *b, const uint32_t *p, unsigned bind, uint32_t coord_type) {
    uint32_t f=b->f, size=b->small, lod=b->zero;
    // R16 has four levels (1024, 512, 256, 128), RGBA16 one (256).
    // Nearest mip with zero bias, clamp to the view. Snap the taps to
    // texel centres so the sampler still handles boundary wrap and layer.
    if (bind==1) {
        uint32_t shifted=t32_binary(b,131,f,p[6],b->half);
        uint32_t clamped=b->next++;
        T32_EMIT(12,f,clamped,b->glsl,43,shifted,b->zero,b->three); // FClamp
        lod=b->next++;
        T32_EMIT(12,f,lod,b->glsl,9,clamped); // Ceil
        uint32_t factor=b->next++;
        T32_EMIT(12,f,factor,b->glsl,29,lod); // Exp2
        size=t32_binary(b,136,f,b->large,factor);
    }
    t32_bilerp(b,p,coord_type,size,lod);
}

typedef struct { uint32_t type, elem, binding, length; unsigned set_ok, sampled, variable; } t32_id;
typedef struct { unsigned sites[2], skipped; } terrain32_result;

// Input is an existing SPIR-V shader. A null result always retains it.
static inline uint32_t *terrain32_patch(const uint32_t *src, size_t n, unsigned set, unsigned mask,
                                       size_t *written, terrain32_result *result) {
    *written=0; *result=(terrain32_result){0};
    if (!mask || !src || n<6 || n>(1u<<22) || src[0]!=0x07230203 || !src[3] || src[3]>(1u<<20)) return NULL;
    unsigned bound=src[3];
    t32_id *id=calloc(bound,sizeof *id);
    if (!id) return NULL;
    terrain32_builder buf={.next=bound}, *b=&buf;
    unsigned vertex=0, sites=0;
    size_t mem=0, fn=0;
    // Gather types, descriptor decorations and direct combined-sampler loads.
    for (size_t i=5;i<n;) {
        const uint32_t *p=src+i;
        unsigned len=p[0]>>16, op=p[0]&65535;
        if (!len || len>n-i) goto fail;
        if (op==11 && len==6 && !memcmp(p+2,"GLSL.std.450",13)) b->glsl=p[1];
        if (op==14) mem=i;
        if (op==15 && len>=4 && p[1]==0) vertex=1;
        if (op==54 && !fn) fn=i;
        if (op==71 && len==4 && p[1]<bound) {
            if (p[2]==33) id[p[1]].binding=p[3];
            if (p[2]==34) id[p[1]].set_ok=p[3]==set;
        }
        if (op==22 && len==3 && p[2]==32) b->f=p[1];
        if (op==23 && len==4 && p[1]<bound) { id[p[1]].elem=p[2]; id[p[1]].length=p[3]; }
        if (op==25 && len>=9 && p[1]<bound && p[2]==b->f && p[3]==1 && p[4]!=1 && p[5]==1 && !p[6] && p[7]==1)
            id[p[1]].sampled=1; // OpTypeImage float 2D array, no comparison/MS
        if (op==27 && len==3 && p[1]<bound && p[2]<bound && id[p[2]].sampled) id[p[1]].sampled=2;
        if (op==59 && len>=4 && p[2]<bound && p[3]==0) id[p[2]].variable=1;
        if (op==61 && len>=4 && p[2]<bound && p[1]<bound && p[3]<bound && id[p[1]].sampled==2 &&
            id[p[3]].variable && id[p[3]].set_ok) id[p[2]].binding=id[p[3]].binding;
        // Only result instructions whose type is a known coordinate vector.
        if (len>=3 && p[1]<bound && p[2]<bound && id[p[1]].elem==b->f && b->f &&
            (op==44 || op==46 || op==55 || op==57 || op==61 || (op>=77 && op<=84) ||
             (op>=109 && op<=148) || op==169 || op==245 || op==12)) id[p[2]].type=p[1];
        if (op==88 && len>=7 && p[3]<bound) {
            unsigned bind=id[p[3]].binding;
            if (bind && bind<=2 && (mask & bind) && ++sites>128) goto fail;
        }
        i+=len;
    }
    if (!sites || !vertex || !mem || fn<=mem || !b->f || b->f>=bound) goto fail;
    b->cap=n+64+sites*256;
    b->out=malloc(b->cap*sizeof *src);
    if (!b->out) goto fail;
    memcpy(b->out,src,5*sizeof *src); b->count=5;
    for (size_t i=5;i<n;) {
        const uint32_t *p=src+i;
        unsigned len=p[0]>>16, op=p[0]&65535;
        if (i==mem && !b->glsl) {
            b->glsl=b->next++;
            T32_EMIT(11,b->glsl,0x4c534c47u,0x6474732eu,0x3035342eu,0);
        }
        if (i==fn) {
#define T32_CONST(name,bits) do { b->name=b->next++; T32_EMIT(43,b->f,b->name,bits); } while (0)
            T32_CONST(zero,0); T32_CONST(half,0x3f000000); T32_CONST(one,0x3f800000);
            T32_CONST(three,0x40400000); T32_CONST(large,0x44800000); T32_CONST(small,0x43800000);
#undef T32_CONST
        }
        unsigned bind=op==88 && len>=7 && p[3]<bound ? id[p[3]].binding : 0;
        if (bind && bind<=2 && (mask & bind)) {
            unsigned ct=p[4]<bound ? id[p[4]].type : 0;
            if (i>fn && ct && ct<bound && id[ct].length>=3 && p[1]<bound && id[p[1]].length==4 &&
                id[p[1]].elem==b->f && ((len==7 && p[5]==2) || (len==8 && p[5]==10))) {
                t32_sample(b,p,bind,ct);
                result->sites[bind-1]++; i+=len; continue;
            }
            result->skipped++;
        }
        t32_emit(b,op,p+1,len-1); i+=len;
    }
    if (!b->cap || (!result->sites[0] && !result->sites[1])) goto fail;
    b->out[3]=b->next;
    *written=b->count; free(id);
    return b->out;
fail:
    free(id); free(b->out); return NULL;
}
#undef T32_EMIT
