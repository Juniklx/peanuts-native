#include "../../gfx/vk_android/vka_fg_resample.h"
#include <assert.h>
#include <stdio.h>
int main(void) {
    const double hold=1.0/60;
    for (unsigned fps=30;fps<=60;fps+=5) {
        vkfg_rs s={0}; unsigned n=0,replaced=0;
        uint64_t start=1000000000;
        for(unsigned i=0;i<=fps*10;i++) {
            uint64_t t=start+(uint64_t)(i*1e9/fps+.5);
            vkfg_rs_plan p=vkfg_rs_step(&s,t,hold,2,1);
            if(!i) {assert(!p.n);continue;}
            // Integer nanosecond rounding can leave a sample on the boundary.
            if(!p.n) {n++;continue;}
            assert(p.n<=2);
            n+=p.n; replaced+=p.slot[p.n-1]!=VKFG_RS_CURRENT;
            for(unsigned j=0;j<p.n;j++) {
                assert(p.alpha[j]>0 && p.alpha[j]<=1);
                assert(p.error_ns[j]<=(t-(start+(uint64_t)((i-1)*1e9/fps+.5)))*.125+1);
            }
        }
        assert(n>=595 && n<=605);
        if(fps==40||fps==45||fps==50) assert(replaced>0);
    }
    vkfg_rs s={0};
    assert(!vkfg_rs_step(&s,1000000000,hold,2,1).n);
    assert(!vkfg_rs_step(&s,1100000000,hold,2,1).n);
    assert(!vkfg_rs_step(&s,1125000000,hold,1,1).n);
    assert(!vkfg_rs_step(&s,1150000000,hold,1,0).n && !s.prev);
    // V10 keeps source-grid count, native final and one motion dispatch maximum.
    vkfg_rs_plan p = {.n=2, .slot={VKFG_RS_PREVIOUS, 5}, .alpha={.04,.74}};
    p=vkfg_rs_real_first(p,25000000);
    assert(p.n==2 && p.slot[0]==3 && p.slot[1]==VKFG_RS_CURRENT);
    assert(fabs(p.error_ns[0]-5250000)<1 && fabs(p.error_ns[1]-6500000)<1);
    p=(vkfg_rs_plan){.n=1,.slot={0},.alpha={.5}};
    p=vkfg_rs_real_first(p,25000000);
    assert(p.n==1 && p.slot[0]==VKFG_RS_CURRENT && p.error_ns[0]==12500000);
    assert(!vkfg_rs_real_first((vkfg_rs_plan){0},0).n);
    for(unsigned fps=30;fps<=60;fps+=5) {
        vkfg_rs grid={0}; unsigned outputs=0, generated=0, inputs=0;
        uint64_t prev=0;
        for(unsigned i=0;i<=fps*10;i++) {
            uint64_t now=1000000000+(uint64_t)(i*1e9/fps+.5);
            vkfg_rs_plan q=vkfg_rs_step(&grid,now,hold,2,1);
            if(q.n) {
                unsigned n=q.n; q=vkfg_rs_real_first(q,now-prev);
                assert(q.n==n && q.slot[n-1]==VKFG_RS_CURRENT);
                if(n==2) assert(q.slot[0]<VKFG_RS_PREVIOUS);
                generated+=n-1;
            }
            if(i){outputs+=q.n?q.n:1;inputs++;}
            prev=now;
        }
        assert(outputs>=595 && outputs<=605);
        assert(outputs==inputs+generated && generated<=inputs);
    }
    assert(vkfg_rs_motion_count((vkfg_rs_plan){0}, 2)==2);
    assert(vkfg_rs_motion_count((vkfg_rs_plan){.n=1,.slot={VKFG_RS_CURRENT}}, 2)==0);
    assert(vkfg_rs_motion_count((vkfg_rs_plan){.n=2,.slot={VKFG_RS_PREVIOUS,VKFG_RS_CURRENT}}, 0)==0);
    assert(vkfg_rs_motion_count((vkfg_rs_plan){.n=2,.slot={0,VKFG_RS_CURRENT}}, 0)==1);
    assert(vkfg_rs_motion_count((vkfg_rs_plan){.n=2,.slot={3,5}}, 0)==2);
    puts("t_android_fg_resample: ok");return 0;
}
