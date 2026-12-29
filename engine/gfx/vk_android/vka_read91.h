#pragma once
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

// V89 capture order. Never select all modules sharing an attachment format.
static inline unsigned read91_target(uint64_t key) {
    static const uint64_t keys[] = {
        UINT64_C(0x1b7a33a867bfa797), UINT64_C(0xfd374d26e6e1e536),
        UINT64_C(0xcff15d8a730ad03f), UINT64_C(0x369639ac7b3d0d8e),
        UINT64_C(0x0610da4424c4aa56), UINT64_C(0x8ed0c21be148db06),
        UINT64_C(0x6f8fe890a099ffbb), UINT64_C(0xbf01060d276318e4),
        UINT64_C(0x99d87736df92ee5f), UINT64_C(0x4d96c21688181ae8),
        UINT64_C(0xbd7ffdd435c6c3bc), UINT64_C(0xecb4242efaf4042b)
    };
    for (unsigned i = 0; i < sizeof keys / sizeof keys[0]; ++i)
        if (key == keys[i]) return i + 1;
    return 0;
}

typedef struct {
    unsigned samples, fetches, gathers, reads, blocks, branches, stores, loads;
    unsigned alu16, alu32, ext, decorated, repeats, replaced;
} read91_stats;

typedef struct { unsigned char decorated, width; } read91_id;

// Only cross instructions that cannot alter memory or the active lanes.
// In particular calls, writes, barriers, labels and unknown extensions reset
// the table. Even an OpLoad with additional memory operands ends a run.
static inline int read91_pure(unsigned op, unsigned len) {
    return op == 0 || (op == 61 && len == 4) || op == 65 || op == 66 ||
           (op >= 77 && op <= 84) || op == 86 || op == 100 ||
           (op >= 109 && op <= 116) || (op >= 124 && op <= 152) ||
           (op >= 154 && op <= 205);
}

// Input is the already translated module. No modification to the pack or
// caller's words. Compact each duplicate to OpCopyObject, keeping all IDs.
static inline int read91_run(const uint32_t *w, size_t n, uint32_t *out,
                             size_t *used, read91_stats *s) {
    *s = (read91_stats){0};
    *used = 0;
    if (!w || n < 5 || n > (1u<<22) || w[0] != 0x07230203 || !w[3] || w[3] > (1u<<20)) return 0;
    const uint32_t bound = w[3];
    read91_id *ids = calloc(bound, sizeof *ids);
    if (!ids) return 0;
    for (size_t i=5; i<n;) {
        unsigned op=w[i]&65535u, len=w[i]>>16;
        if (!len || len>n-i || op==73 || op==74 || op==75) goto bad;
        if (op==71 || op==332 || op==5632) {
            if (len<3 || w[i+1]>=bound) goto bad;
            ids[w[i+1]].decorated=1;
        }
        if (op==22 && len==3 && w[i+1]<bound) ids[w[i+1]].width=(unsigned char)w[i+2];
        if (op==23 && len==4 && w[i+1]<bound && w[i+2]<bound)
            ids[w[i+1]].width=ids[w[i+2]].width;
        i+=len;
    }
    enum { LIMIT91=64 };
    size_t seen[LIMIT91], pos=5;
    unsigned count=0;
    if (out) memcpy(out,w,5*sizeof *out);
    for (size_t i=5; i<n;) {
        unsigned op=w[i]&65535u, len=w[i]>>16;
        s->blocks+=op==248;
        s->branches+=op==250 || op==251;
        s->samples+=op>=87 && op<=94;
        s->fetches+=op==95;
        s->gathers+=op==96 || op==97;
        s->reads+=op==98;
        s->stores+=op==99;
        s->loads+=op==61;
        s->ext+=op==12;
        if (op>=126 && op<=148 && len>=3 && w[i+1]<bound) {
            s->alu16+=ids[w[i+1]].width==16;
            s->alu32+=ids[w[i+1]].width==32;
        }
        uint32_t prior=0;
        if (op==87 || op==88 || op==95) {
            if (len<5 || !w[i+2] || w[i+2]>=bound || w[i+1]>=bound ||
                w[i+3]>=bound || w[i+4]>=bound) goto bad;
            // Exclude volatile, visibility, extension operands and decorated results.
            if (len>5 && (w[i+5]&~0xffu)) count=0;
            else if (ids[w[i+2]].decorated) ++s->decorated;
            else {
                unsigned repeated=0;
                for (unsigned j=0;j<count;j++) {
                    size_t a=seen[j];
                    repeated |= w[a+3]==w[i+3];
                    if (w[a]==w[i] && w[a+1]==w[i+1] &&
                        !memcmp(w+a+3,w+i+3,(len-3)*sizeof *w)) {
                        prior=w[a+2];
                        break;
                    }
                }
                s->repeats+=repeated;
                if (!prior && count<LIMIT91) seen[count++]=i;
            }
        } else if (!read91_pure(op,len)) count=0;
        if (prior) {
            ++s->replaced;
            if (out) {
                out[pos]=(4u<<16)|83u;
                out[pos+1]=w[i+1]; out[pos+2]=w[i+2]; out[pos+3]=prior;
            }
            pos+=4;
        } else {
            if (out) memcpy(out+pos,w+i,len*sizeof *w);
            pos+=len;
        }
        i+=len;
    }
    *used=pos;
    free(ids);
    return 1;
bad:
    free(ids);
    return 0;
}
