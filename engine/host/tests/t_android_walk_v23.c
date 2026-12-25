// Compare the direct path with the generic walker, including refusals and guest reads.
#include "../../gfx/vk_android/vka_bind.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static uint32_t seed = 123;
static uint32_t roll(void) { seed = seed * 1664525u + 1013904223u; return seed; }
static int read_word(void *ctx, uint64_t addr, void *dst, size_t n) {
    uint64_t *trace = ctx;
    *trace = (*trace * 65537u) ^ (addr + n);
    uint64_t v = addr * 123456789u;
    assert(n <= sizeof v);
    memcpy(dst, &v, n);
    return 1;
}
static int equal(const vka_res *a, const vka_res *b) {
    return a->what == b->what && a->desc == b->desc && a->flags == b->flags && a->dim == b->dim &&
           a->binding == b->binding && a->elem == b->elem && a->bank == b->bank &&
           a->tid == b->tid && a->sid == b->sid && a->addr == b->addr && a->size == b->size;
}

int main(void) {
    vka_bstate s = {0};
    for (int st=0; st<VKA_NSTAGE; st++) {
        for (int i=0; i<16; i++) {
            s.ubo[st][i]=(vka_range){i ? 0x1000u+17u*i : 0,128};
            s.ssbo[st][i]=(vka_range){i ? 0x2000u+33u*i : 0,i%2 ? 0 : 64};
        }
        for (int i=0; i<VKA_NTEX; i++) s.tex[st][i]=((i+261u)<<20) | (i+240u);
        for (int i=0; i<32; i++) s.img[st][i]=i+250u;
        for (int i=0; i<128; i++) s.samp[st][i]=(i+220u)<<20;
    }
    uint64_t simple=0;
    const int regs[]={-1,0,1,2,8,15,16,31,32,40,127,128,255,256};
    for (unsigned trial=0; trial<100000; trial++) {
        int st=(int)(trial%8), max=trial%13 ? 32 : (int)(trial%4);
        s.tex_base=trial%3 ? 1000 : 0; s.samp_base=trial%3 ? 700 : 0;
        s.tex_first=s.samp_first=trial%2 ? 256 : 0;
        dmsh_vk_entry e={.bind_count=1+trial%8};
        dmsh_vk_bind b[8]={0};
        for (unsigned i=0; i<e.bind_count; i++) {
            b[i].kind=i ? (roll()>>16)%28 : trial%11+1;
            b[i].count=(roll()>>16)%5==0 ? 3 : (roll()>>18)%2;
            b[i].desc=trial%3 ? 7 : 1;
            b[i].binding=i+1;
            b[i].reg=regs[(roll()>>16)%14];
            b[i].sreg=regs[(roll()>>16)%14];
            b[i].off=4; b[i].soff=8;
            b[i].skind=(roll()>>16)%18;
            b[i].flags=trial%11==0 ? DMSH_VK_BF_NOSLOT : trial%23==0 ? VKA_BF_TABPOOL : 0;
            if ((roll()>>16)%41==0) b[i].set=DMSH_VK_SET_POOL;
        }
        vka_res a[33]={0}, c[33]={0};
        char wa[160]={0}, wc[160]={0};
        int pa=0, pc=0;
        uint64_t ta=0, tc=0;
        unsigned align=trial%5 ? 256 : 0;
        int na=vka_walk(&s,st,&e,b,align,16,read_word,&ta,a,max,&pa,wa,sizeof wa);
        int nc=vka_walk_v23(&s,st,&e,b,align,16,read_word,&tc,c,max,&pc,wc,sizeof wc,&simple);
        assert(na==nc && ta==tc && pa==pc && !strcmp(wa,wc));
        for (int i=0;i<=max;i++) assert(equal(a+i,c+i));
        assert(!a[max].binding && !c[max].binding);
    }
    assert(simple>10000);
    printf("FG-V23 walker: 100000 equivalent trials, %llu direct records\n",(unsigned long long)simple);
}
