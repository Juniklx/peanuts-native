// V89: narrowly guarded word deltas reproduced from the five V88 UI overrides.
// No game shader blobs embedded. Indices refer to the unmodified module.
#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <stdatomic.h>
typedef struct { size_t at, remove, add; uint32_t old, words[17]; } v89_edit;
typedef struct { const char *key; size_t in, out; uint64_t before, after; const v89_edit *ed; size_t n; } v89_rule;
static const v89_edit e_fix927[] = {
    {3, 1, 1, 0x19b, {0x1a0}},
    {426, 0, 8, 0, {0x4002b, 0x4, 0x19b, 0x3d23d70a, 0x4002b, 0x4, 0x19c, 0x3f855555}},
    {572, 0, 17, 0, {0x50083, 0x4, 0x19d, 0xbd, 0x19b, 0x7000c, 0x4, 0x19e, 0x9d, 0x28, 0x19d, 0xa0, 0x50085, 0x4, 0x19f, 0x19e, 0x19c}},
    {584, 1, 1, 0xbd, {0x19f}},
    {885, 1, 1, 0xbd, {0x19f}},
    {1140, 1, 1, 0xbd, {0x19f}},
};
static const v89_edit e_fix87[] = {
    {3, 1, 1, 0xce, {0xd3}},
    {377, 0, 8, 0, {0x4002b, 0x4, 0xce, 0x3d23d70a, 0x4002b, 0x4, 0xcf, 0x3f855555}},
    {665, 0, 17, 0, {0x50083, 0x4, 0xd0, 0x9d, 0xce, 0x7000c, 0x4, 0xd1, 0x87, 0x28, 0xd0, 0x71, 0x50085, 0x4, 0xd2, 0xd1, 0xcf}},
    {667, 1, 1, 0x9d, {0xd2}},
};
static const v89_edit e_fix11[] = {
    {3, 1, 1, 0x151, {0x156}},
    {422, 0, 8, 0, {0x4002b, 0x4, 0x151, 0x3d23d70a, 0x4002b, 0x4, 0x152, 0x3f855555}},
    {976, 0, 17, 0, {0x50083, 0x4, 0x153, 0x120, 0x151, 0x7000c, 0x4, 0x154, 0xcd, 0x28, 0x153, 0x9d, 0x50085, 0x4, 0x155, 0x154, 0x152}},
    {978, 1, 1, 0x120, {0x155}},
};
static const v89_edit e_21c[] = {
    {3, 1, 1, 0x18b, {0x18e}},
    {440, 0, 4, 0, {0x4002b, 0x4, 0x18b, 0x3f000000}},
    {1236, 0, 10, 0, {0x500ba, 0x5a, 0x18c, 0x170, 0x18b, 0x500a7, 0x5a, 0x18d, 0x188, 0x18c}},
    {1240, 1, 1, 0x188, {0x18d}},
};
static const v89_edit e_aa209[] = {
    {3, 1, 1, 0x12c, {0x12f}},
    {410, 0, 4, 0, {0x4002b, 0x4, 0x12c, 0x3f000000}},
    {1044, 0, 10, 0, {0x500ba, 0x48, 0x12d, 0x111, 0x12c, 0x500a7, 0x48, 0x12e, 0x129, 0x12d}},
    {1048, 1, 1, 0x129, {0x12e}},
};
static const v89_rule v89_rules[] = {
    {"927c123422ea91e2", 1431, 1456, UINT64_C(0x3e0178575ab8b034), UINT64_C(0xa4dfdf2540bd1886), e_fix927, sizeof e_fix927/sizeof e_fix927[0]},
    {"87d900168952ea49", 811, 836, UINT64_C(0x35bd6bcf182a69ed), UINT64_C(0x5056ff81a23f76ce), e_fix87, sizeof e_fix87/sizeof e_fix87[0]},
    {"11bb9006c60d49d6", 1122, 1147, UINT64_C(0x786903f714e130cd), UINT64_C(0xe1a90bd04f056b0a), e_fix11, sizeof e_fix11/sizeof e_fix11[0]},
    {"21c3455c9a5c4bf9", 1250, 1264, UINT64_C(0x0a57615a654c170a), UINT64_C(0x183466b4d661c5e3), e_21c, sizeof e_21c/sizeof e_21c[0]},
    {"aa209f57b133e862", 1058, 1072, UINT64_C(0xb8873f897db0a3af), UINT64_C(0x684a6a6477822d7d), e_aa209, sizeof e_aa209/sizeof e_aa209[0]},
};
static uint64_t v89_hash(const uint32_t *w, size_t n) {
    uint64_t h = UINT64_C(14695981039346656037);
    for (size_t i=0; i<n; ++i) for (unsigned shift=0; shift<32; shift+=8)
        h = (h ^ ((w[i] >> shift) & 255u)) * UINT64_C(1099511628211);
    return h;
}
static uint32_t *v89_ui_fix(uint32_t *w, size_t *nb) {
    if (*nb % 4) return w;
    size_t n=*nb/4;
    static _Atomic unsigned logged[sizeof v89_rules/sizeof v89_rules[0]];
    for (size_t i=0; i<sizeof v89_rules/sizeof v89_rules[0]; ++i) {
        const v89_rule *r=&v89_rules[i];
        if (n!=r->in || v89_hash(w,n)!=r->before) continue;
        size_t src=0,dst=0; uint32_t *o=malloc(r->out*4);
        if (!o) return w;
        for (size_t j=0;j<r->n;++j) {
            const v89_edit *e=&r->ed[j];
            if(e->at<src || e->at>n || e->remove>n-e->at ||
               (e->remove && w[e->at]!=e->old) || e->add>17 ||
               e->at-src>r->out-dst || e->add>r->out-dst-(e->at-src)) goto reject;
            size_t keep=e->at-src;
            memcpy(o+dst,w+src,keep*4); dst+=keep;
            memcpy(o+dst,e->words,e->add*4); dst+=e->add;
            src=e->at+e->remove;
        }
        if(n-src!=r->out-dst) goto reject;
        memcpy(o+dst,w+src,(n-src)*4);
        if(v89_hash(o,r->out)!=r->after) goto reject;
        free(w); *nb=r->out*4;
        if(!atomic_exchange_explicit(&logged[i],1,memory_order_relaxed))
            fprintf(stderr,"[dm] V89 UI fix: %s (%zu -> %zu bytes)\n",r->key,n*4,*nb);
        return o;
reject:
        free(o); return w;
    }
    return w;
}
