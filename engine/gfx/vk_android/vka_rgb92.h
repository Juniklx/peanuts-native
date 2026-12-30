#pragma once
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

// Final RGB expressions only. A reference count includes the definition.
// Count even function literals resembling IDs: false positives can only exclude a value.
// Thus decorated results and values shared with alpha, depth, control flow,
// derivatives or texture coordinates cannot enter the single-use walk.
typedef struct {
    uint32_t def, refs, last94, root94;
    unsigned char lanes, output, location, blocked, index, ptr, mark;
} rgb92_id;
typedef struct {
    unsigned outputs, stores, roots, shared, stops, add, mul, fma, marked;
    const char *reason;
    unsigned opcode, operand, length, refs;
    unsigned reads94, inserts94, alpha94, consumer94, index94;
} rgb92_stats;

static inline void rgb92_walk(const uint32_t *w, rgb92_id *ids, uint32_t bound,
                              uint32_t glsl, uint32_t id, unsigned budget,
                              unsigned hops, rgb92_stats *s) {
    if (!budget || !hops || !id || id >= bound || s->marked >= 48) return;
    rgb92_id *v = &ids[id];
    if (!v->def) { ++s->stops; return; }
    if (v->refs != 2 || v->mark) { ++s->shared; return; }
    const uint32_t *p = w + v->def;
    unsigned op = p[0] & 65535, len = p[0] >> 16;
    if (p[1] >= bound || !ids[p[1]].lanes) return;
    unsigned first = 3;
    if (op == 80 || op == 81 || op == 83) {
        // Construct, extract and copy are transparent but never decorated.
        unsigned end = op == 80 ? len : 4;
        for (unsigned j=3; j<end; ++j)
            rgb92_walk(w,ids,bound,glsl,p[j],budget,hops-1,s);
        return;
    }
    if (ids[p[1]].lanes > 3) { ++s->stops; return; }
    if ((op == 129 || op == 131) && len == 5) ++s->add; // FAdd, FSub
    else if ((op == 133 || op == 142) && len == 5) ++s->mul; // FMul, VectorTimesScalar
    else if (op == 12 && len == 8 && glsl && p[3] == glsl && p[4] == 50) {
        ++s->fma;
        first = 5;
    } else { ++s->stops; return; }
    v->mark = 1;
    ++s->marked;
    for (unsigned j=first; j<len; ++j)
        rgb92_walk(w,ids,bound,glsl,p[j],budget-1,hops-1,s);
}

// A whole-output read may only preserve lanes in a single component
// replacement stored back to the same output, or extract untouched alpha.
// Every other use (including a second reader) vetoes the entire module.
static inline int rgb94_read(const uint32_t *w, size_t at, rgb92_id *ids,
                             unsigned bound, unsigned color, rgb92_stats *s) {
    const uint32_t *p=w+at;
    ++s->reads94;
    if ((p[0]>>16)!=4 || p[2]>=bound || ids[color].output!=4) return 0;
    const rgb92_id *load=&ids[p[2]];
    s->refs=load->refs;
    if (load->last94<=at) return 0;
    const uint32_t *q=w+load->last94;
    unsigned op=q[0]&65535, len=q[0]>>16;
    s->consumer94=op;
    s->index94=(op==81 && len==5) ? q[4] : (op==82 && len==6) ? q[5] : 4;
    if (load->refs!=2) return 0;
    if (op==81 && len==5 && q[3]==p[2] && q[4]==3) {
        ++s->alpha94;
        return 1;
    }
    if (op!=82 || len!=6 || q[4]!=p[2] || q[5]>3 || q[2]>=bound ||
        q[3]>=bound || q[1]!=p[1]) return 0;
    rgb92_id *insert=&ids[q[2]];
    if (insert->refs!=2 || insert->last94<=load->last94) return 0;
    const uint32_t *store=w+insert->last94;
    if (store[0]!=((3u<<16)|62u) || store[1]!=color || store[2]!=q[2]) return 0;
    if (q[5]<3) insert->root94=q[3];
    ++s->inserts94;
    return 1;
}

// Return an owned SPIR-V copy, or NULL for an unchanged module. The driver
// may retain FP32. No new capability, type, interface or descriptor is needed.
static inline uint32_t *rgb92_patch(const uint32_t *w, size_t n, size_t *used, rgb92_stats *s, int allow94) {
    *s=(rgb92_stats){.reason="invalid_module"};
    *used=n;
    if (!w || n<5 || n>(1u<<22) || w[0]!=0x07230203 || !w[3] || w[3]>(1u<<20)) return NULL;
    uint32_t bound=w[3], glsl=0, color=0;
    size_t insert=0, body=0;
    rgb92_id *ids=calloc(bound,sizeof *ids);
    uint32_t *out=NULL;
    if (!ids) { s->reason="allocation"; return NULL; }
    for (size_t i=5;i<n;) {
        const uint32_t *p=w+i;
        unsigned op=p[0]&65535, len=p[0]>>16;
        if (!len || len>n-i || op==73 || op==74 || op==75 || op==332 || op==5632) goto done;
        // Function-local arithmetic results cannot feed global constants.
        // In particular, do not count the Location decoration number (30)
        // as a use of a result that happens to have ID 30.
        if (body) for (unsigned j=1;j<len;++j) if (p[j]<bound) {
            ++ids[p[j]].refs;
            if (allow94) ids[p[j]].last94=(uint32_t)i;
        }
        if (op==11 && len==6 && !memcmp(p+2,"GLSL.std.450",13)) glsl=p[1];
        if (op==71) {
            if (len<3 || p[1]>=bound) goto done;
            ++ids[p[1]].refs;
            if (len==4 && p[2]==30 && !p[3]) { ids[p[1]].location=1; insert=i; }
            else ids[p[1]].blocked=1;
        }
        if (op==22 && len==3 && p[1]<bound && p[2]==32) ids[p[1]].lanes=1;
        if (op==23 && len==4 && p[1]<bound && p[2]<bound && ids[p[2]].lanes==1 &&
            p[3]>=2 && p[3]<=4) ids[p[1]].lanes=(unsigned char)p[3];
        if (op==32 && len==4 && p[1]<bound && p[2]==3 && p[3]<bound)
            ids[p[1]].ptr=ids[p[3]].lanes;
        if (op==43 && len==4 && p[2]<bound && p[3]<=3) ids[p[2]].index=(unsigned char)(p[3]+1);
        if (op==59 && len==4 && p[3]==3 && p[1]<bound && p[2]<bound &&
            ids[p[2]].location && !ids[p[2]].blocked && ids[p[1]].ptr) {
            if (color) { s->reason="multiple_outputs"; goto done; }
            color=p[2]; ids[color].output=ids[p[1]].ptr; ++s->outputs;
        }
        if (op==54 && !body) body=i;
        if (body && len>=4 && (op==12 || op==80 || op==81 || op==83 ||
            op==129 || op==131 || op==133 || op==142)) {
            if (!p[2] || p[2]>=bound) goto done;
            ids[p[2]].def=(uint32_t)i;
        }
        i+=len;
    }
    if (!body || !insert || insert>=body) { s->reason="no_location_zero"; goto done; }
    if (!color) { s->reason="no_eligible_output"; goto done; }
    s->reason="no_store";
    // Refuse unproven reads, pointer escapes, dynamic indexing and unusual stores.
    // Only direct stores and single-use constant component pointers qualify.
    for (size_t i=body;i<n;i+=w[i]>>16) {
        const uint32_t *p=w+i;
        unsigned op=p[0]&65535, len=p[0]>>16;
        for (unsigned j=1;j<len;j++) if (p[j]==color) {
            // Composite indices are literal words, even if equal to the output ID.
            if (allow94 && ((op==81 && j>=4) || (op==82 && j>=5))) continue;
            if (op==62 && j==1 && len==3) continue;
            if (allow94 && op==61 && j==3 && rgb94_read(w,i,ids,bound,color,s)) continue;
            if ((op==65 || op==66) && j==3 && len==5 && p[2]<bound && p[4]<bound &&
                ids[p[2]].refs==2 && ids[p[4]].index && ids[p[4]].index<=ids[color].output)
                ids[p[2]].output=ids[p[4]].index;
            else {
                s->reason=op==61 ? "output_read" : op==62 ? "store_shape" :
                    (op==65 || op==66) ? "component_access" : "output_operand";
                s->opcode=op; s->operand=j; s->length=len;
                if ((op==65 || op==66) && len>2 && p[2]<bound) s->refs=ids[p[2]].refs;
                goto done;
            }
        }
    }
    for (size_t i=body;i<n;i+=w[i]>>16) {
        const uint32_t *p=w+i;
        unsigned op=p[0]&65535, len=p[0]>>16;
        for (unsigned j=1;j<len;++j) if (p[j]<bound && p[j]!=color && ids[p[j]].output &&
            !((j==2 && (op==65 || op==66)) || (j==1 && op==62 && len==3))) {
            s->reason="component_operand"; s->opcode=op; s->operand=j; s->length=len;
            s->refs=ids[p[j]].refs;
            goto done;
        }
        if (op!=62 || len!=3 || p[1]>=bound || !ids[p[1]].output || p[2]>=bound) continue;
        ++s->stores;
        if (p[1]==color && ids[p[2]].root94) {
            ++s->roots;
            rgb92_walk(w,ids,bound,glsl,ids[p[2]].root94,3,6,s);
        } else if (ids[p[1]].output<=3) {
            ++s->roots;
            rgb92_walk(w,ids,bound,glsl,p[2],3,6,s);
        } else if (p[1]==color && ids[p[2]].def && ids[p[2]].refs==2) {
            // vec4 constructed from scalars/vectors. The last constituent
            // contains alpha. Skip that entire constituent, even if packed.
            const uint32_t *q=w+ids[p[2]].def;
            if ((q[0]&65535)!=80) continue;
            for (unsigned j=3;j+1<(q[0]>>16);++j) {
                ++s->roots;
                rgb92_walk(w,ids,bound,glsl,q[j],3,6,s);
            }
        }
    }
    if (s->stores) s->reason=s->roots ? "no_arithmetic" : "no_rgb_root";
    if (s->marked) {
        out=malloc((n+3*s->marked)*sizeof *out);
        if (!out) { s->reason="allocation"; goto done; }
        s->reason="eligible";
        memcpy(out,w,insert*sizeof *out);
        size_t pos=insert;
        for (uint32_t id=1;id<bound;++id) if (ids[id].mark) {
            out[pos++]=(3u<<16)|71u; out[pos++]=id; out[pos++]=0; // OpDecorate RelaxedPrecision
        }
        memcpy(out+pos,w+insert,(n-insert)*sizeof *out);
        *used=n+pos-insert;
    }
done:
    free(ids);
    return out;
}
