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
    puts("t_android_lsfg_dispatch_plan: ok");
    return 0;
}
