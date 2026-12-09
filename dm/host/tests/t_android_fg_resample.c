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
    puts("t_android_fg_resample: ok");return 0;
}
