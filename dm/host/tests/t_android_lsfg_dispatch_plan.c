#include "../../gfx/vk_android/lsfg/lsfg_dispatch_plan.h"
#include <assert.h>
#include <stdio.h>
int main(void) {
    for (int paired=0;paired<=1;paired++) {
        int g=0,d=0,both=0;
        for(unsigned i=0;i<lsfg_fine_steps(paired);i++) {
            lsfg_fine_step p=lsfg_fine_at(paired,i);
            assert(p.gamma>=0 || p.delta>=0);
            if(p.gamma>=0) assert(p.gamma==g++);
            if(p.delta>=0) assert(p.delta==d++);
            if(p.gamma>=0 && p.delta>=0) both++;
        }
        assert(g==5 && d==10 && both==(paired?5:0));
        assert(4*5+3*lsfg_fine_steps(paired)+1==(paired?51:66));
    }
    for (int enabled=0;enabled<=1;enabled++) for(int paired=0;paired<=1;paired++) {
        unsigned reused=0;
        for (unsigned i=4;i<7;i++) reused += lsfg_share_seed(enabled, paired, i>4);
        assert(reused==(enabled && paired ? 2u : 0u));
        assert(!lsfg_share_seed(enabled, paired, 0));
    }
    // Shared seeds are read by stage 1 in both branches before stage 2.
    lsfg_fine_step a=lsfg_fine_at(1,0), b=lsfg_fine_at(1,1), d=lsfg_fine_at(1,2);
    assert(a.gamma==0 && a.delta==0 && b.gamma==1 && b.delta==1 && d.gamma==2 && d.delta==2);
    puts("t_android_lsfg_dispatch_plan: ok");
    return 0;
}
