// BOTW 1.9.0 terrain preparation. Only direct combined samplers observed with
// R16_UNORM, linear min/mag and either a one-level 2D tile or a pinned array
// level. Do not infer a shader's format from its key alone: two also read RGBA8.
#pragma once
#include "vka_terrain32.h"

typedef struct { unsigned group, binding, side; } t33_rule;
static inline t33_rule terrain33_rule(uint64_t key) {
    switch (key) {
    case UINT64_C(0xef9e314de2941c4d): return (t33_rule){1,257,256};
    case UINT64_C(0xeb0afe555b86da79): return (t33_rule){1,258,256};
    case UINT64_C(0x3b3a0fd3c9dc4abb):
    case UINT64_C(0x9a08f70c2775ebe7): return (t33_rule){2,257,256};
    default: return (t33_rule){0,0,0};
    }
}

// FG-V34: these lighting variants also run with the direct shadow comparison
// draws suppressed. In the BOTW 1.9.0 trace each selected binding uses a single
// 96x96 R16_UNORM image, linear min/mag, white border, comparison disabled.
// Group 1 matches exactly one 2D size. Do not touch the D16 array or its copy.
static inline t33_rule light34_rule(uint64_t key) {
    switch (key) {
    case UINT64_C(0xaafe364101139e6e):
    case UINT64_C(0x2cf39271f4d646f8): return (t33_rule){1,259,96};
    case UINT64_C(0x5e6a5ab088691322):
    case UINT64_C(0xce0c19a1911771bb): return (t33_rule){1,258,96};
    default: return (t33_rule){0,0,0};
    }
}

// FG-V38: bindings observed during rain. Keep the separate 448x448
// shadow input untouched even when it also uses R16_UNORM.
static inline t33_rule rain38_rule(uint64_t key) {
    switch (key) {
    case UINT64_C(0x7b67ec50b3fd034c):
    case UINT64_C(0x89c4fd9e9e4f3990):
    case UINT64_C(0xf7ae566954720d53): return (t33_rule){1,259,96};
    case UINT64_C(0x87ace655ef1c9d07): return (t33_rule){1,260,96};
    default: return (t33_rule){0,0,0};
    }
}

typedef struct { uint32_t ui, dims, boolean, bool4, zero, one, tile; } t33_types;
typedef struct { uint32_t elem, count, image, coord; unsigned set_ok, target, variable; } t33_id;
typedef struct { unsigned sites, skipped, fetches, op, len, mask, coord, result, extended; } t33_report;
#define T33(op,...) t32_emit(b,op,(const uint32_t[]){__VA_ARGS__},sizeof((const uint32_t[]){__VA_ARGS__})/sizeof(uint32_t))

static inline void t33_declare(terrain32_builder *b, t33_types *t, unsigned rank, unsigned side, int extra) {
    if (!t->ui) { t->ui=b->next++; T33(21,t->ui,32,0); }
    if (!t->dims) { t->dims=b->next++; T33(23,t->dims,t->ui,rank); }
    if (!t->boolean) { t->boolean=b->next++; T33(20,t->boolean); }
    if (!t->bool4) { t->bool4=b->next++; T33(23,t->bool4,t->boolean,4); }
    t->zero=b->next++; T33(43,t->ui,t->zero,0);
    if (extra) { t->one=b->next++; T33(43,t->ui,t->one,1); }
    t->tile=b->next++; T33(43,t->ui,t->tile,side);
    b->zero=b->next++; T33(43,b->f,b->zero,0);
    b->half=b->next++; T33(43,b->f,b->half,0x3f000000);
    b->one=b->next++; T33(43,b->f,b->one,0x3f800000);
}

// FG-V42: only the two fragment keys which skipped a sample on device.
static inline int terrain42_key(uint64_t key) {
    return key==UINT64_C(0xeb0afe555b86da79) || key==UINT64_C(0x3b3a0fd3c9dc4abb);
}

// Valid SPIR-V library inputs. Bias, Grad and MinLod can be ignored for the
// centre taps only when the view exposes exactly one mip. Preserve ConstOffset.
static inline int terrain42_operands(unsigned op,unsigned len,unsigned mask) {
    if (len<6 || len>10 || (mask & ~143u)) return 0;
    unsigned mode=mask&7u;
    if (op==87 ? mode>1 : op!=88 || (mode!=2 && mode!=4)) return 0;
    if (mode==2 && (mask&128u)) return 0;
    return len==6u+(mode==4 ? 2u : !!mode)+!!(mask&8u)+!!(mask&128u);
}

static inline void t33_sample(terrain32_builder *b, const t33_types *t, unsigned group,
                              const uint32_t *p, uint32_t image_type, uint32_t ct, int extended) {
    // Query level zero of the actual Vulkan view. fb_view_levels rebases
    // a pinned mip to level zero when building the next level in the array.
    uint32_t img=b->next++, dims=b->next++, x=b->next++, y=b->next++;
    T33(100,image_type,img,p[3]); // OpImage
    T33(103,t->dims,dims,img,t->zero); // OpImageQuerySizeLod
    T33(81,t->ui,x,dims,0);
    T33(81,t->ui,y,dims,1);
    uint32_t square=t32_binary(b,170,t->boolean,x,y);
    uint32_t match=t32_binary(b,group==1 ? 170 : 174,t->boolean,x,t->tile);
    uint32_t ok=t32_binary(b,167,t->boolean,square,match);
    if (extended) {
        uint32_t levels=b->next++;
        T33(106,t->ui,levels,img); // OpImageQueryLevels
        uint32_t single=t32_binary(b,170,t->boolean,levels,t->one);
        ok=t32_binary(b,167,t->boolean,ok,single);
    }
    uint32_t pred=b->next++, size=b->next++;
    T33(80,t->bool4,pred,ok,ok,ok,ok);
    T33(112,b->f,size,x); // OpConvertUToF
    // Retain the original sample for the smaller colour/normal textures.
    // No divergent control flow around derivative-based instructions.
    uint32_t orig[10], len=p[0]>>16;
    memcpy(orig,p,len*sizeof *p);
    orig[2]=b->next++;
    t32_emit(b,p[0]&65535,orig+1,len-1);
    uint32_t taps[]={0,p[1],b->next++,p[3],p[4],2,b->zero,0};
    if (len>=6 && (p[5]&8u)) {
        taps[5]=10; taps[7]=p[len-1-!!(p[5]&128u)]; // keep ConstOffset
    }
    t32_bilerp(b,taps,ct,size,b->zero);
    T33(169,p[1],p[2],pred,taps[2],orig[2]); // OpSelect
}

// Only for valid library modules. Reject unknown forms, including separate
// sampler/image objects, unsupported image operands and non-float results.
static inline uint32_t *terrain33_transform(const uint32_t *src, size_t n, unsigned set, t33_rule rule,
                                        size_t *written, t33_report *stats, int extra) {
    *written=0; *stats=(t33_report){0};
    if (!rule.group || !rule.side || !src || n<6 || n>(1u<<22) || src[0]!=0x07230203 ||
        !src[3] || src[3]>(1u<<20)) return NULL;
    uint32_t bound=src[3], rank=rule.group==1 ? 2 : 3;
    t33_id *id=calloc(bound,sizeof *id);
    if (!id) return NULL;
    terrain32_builder buf={.next=bound}, *b=&buf;
    t33_types t={0};
    unsigned query=0, fragment=0, sites=0;
    size_t mem=0, fn=0;
    for (size_t i=5;i<n;) {
        const uint32_t *p=src+i;
        unsigned len=p[0]>>16, op=p[0]&65535;
        if (!len || len>n-i) goto fail;
        if (op==17 && len==2 && p[1]==50) query=1;
        if (op==11 && len==6 && !memcmp(p+2,"GLSL.std.450",13)) b->glsl=p[1];
        if (op==14) mem=i;
        if (op==15 && len>=4 && p[1]==4) fragment=1;
        if (op==54 && !fn) fn=i;
        if (op==71 && len==4 && p[1]<bound) {
            if (p[2]==33) id[p[1]].target=p[3]==rule.binding;
            if (p[2]==34) id[p[1]].set_ok=p[3]==set;
        }
        if (op==20 && len==2) t.boolean=p[1];
        if (op==21 && len==4 && p[2]==32 && p[3]==0) t.ui=p[1];
        if (op==22 && len==3 && p[2]==32) b->f=p[1];
        if (op==23 && len==4 && p[1]<bound) {
            id[p[1]].elem=p[2]; id[p[1]].count=p[3];
            if (p[2]==t.ui && p[3]==rank) t.dims=p[1];
            if (p[2]==t.boolean && p[3]==4) t.bool4=p[1];
        }
        if (op==25 && len>=9 && p[1]<bound && p[2]==b->f && p[3]==1 &&
            p[4]!=1 && p[5]==rank-2 && p[6]==0 && p[7]==1) id[p[1]].image=p[1];
        if (op==27 && len==3 && p[1]<bound && p[2]<bound && id[p[2]].image) id[p[1]].image=p[2];
        if (op==59 && len>=4 && p[2]<bound && p[3]==0) id[p[2]].variable=1;
        if (op==61 && len>=4 && p[1]<bound && p[2]<bound && p[3]<bound &&
            id[p[3]].variable && id[p[3]].target && id[p[3]].set_ok) id[p[2]].image=id[p[1]].image;
        if (len>=3 && p[1]<bound && p[2]<bound && b->f && id[p[1]].elem==b->f &&
            (op==44 || op==46 || op==55 || op==57 || op==61 || (op>=77 && op<=84) ||
             (op>=109 && op<=148) || op==169 || op==245 || op==12 ||
             (extra && (op==1 || op==51 || op==52 || (op>=207 && op<=215))))) id[p[2]].coord=p[1];
        if (op==95) stats->fetches++;
        if ((op==87 || op==88) && len>=5 && p[3]<bound && id[p[3]].image && ++sites>128) goto fail;
        i+=len;
    }
    if (src[n-1]!=((1u<<16)|56u) || !sites || !fragment || !mem || fn<=mem || !b->f || b->f>=bound) goto fail;
    b->cap=n+80+sites*320;
    b->out=malloc(b->cap*sizeof *src);
    if (!b->out) goto fail;
    memcpy(b->out,src,5*sizeof *src); b->count=5;
    if (!query) T33(17,50); // ImageQuery
    for (size_t i=5;i<n;) {
        const uint32_t *p=src+i;
        unsigned len=p[0]>>16, op=p[0]&65535;
        if (i==mem && !b->glsl) {
            b->glsl=b->next++;
            T33(11,b->glsl,0x4c534c47u,0x6474732eu,0x3035342eu,0);
        }
        if (i==fn) t33_declare(b,&t,rank,rule.side,extra);
        if ((op==87 || op==88) && len>=5 && p[3]<bound && id[p[3]].image) {
            uint32_t ct=p[4]<bound ? id[p[4]].coord : 0;
            int supported=op==87 ? len==5 || (len==7 && p[5]==8)
                                 : (len==7 && p[5]==2) || (len==8 && p[5]==10);
            unsigned mask=len>5 ? p[5] : 0;
            int extended=extra && !supported && terrain42_operands(op,len,mask);
            stats->op=op; stats->len=len; stats->mask=mask;
            stats->coord=ct && ct<bound ? id[ct].count : 0;
            stats->result=p[1]<bound ? id[p[1]].count : 0;
            if (i>fn && (supported || extended) && ct && ct<bound && id[ct].count>=rank &&
                p[1]<bound && id[p[1]].count==4 && id[p[1]].elem==b->f) {
                t33_sample(b,&t,rule.group,p,id[p[3]].image,ct,extended);
                stats->extended+=extended;
                stats->sites++; i+=len; continue;
            }
            stats->skipped++;
        }
        t32_emit(b,op,p+1,len-1);
        i+=len;
    }
    if (!b->cap || !stats->sites) goto fail;
    b->out[3]=b->next; *written=b->count; free(id); return b->out;
fail:
    free(id); free(b->out); return NULL;
}
static inline uint32_t *terrain33_patch(const uint32_t *src,size_t n,unsigned set,t33_rule rule,
                                       size_t *written,t33_report *stats) {
    return terrain33_transform(src,n,set,rule,written,stats,0);
}
#undef T33
