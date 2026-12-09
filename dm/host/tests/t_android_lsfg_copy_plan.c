#include "../../gfx/vk_android/lsfg/lsfg_copy_plan.h"
#include <assert.h>
#include <stdio.h>
int main(void) {
    assert(lsfg_copy_eligible(1,1,1,1,0,0,2880,1620,2880,1620));
    assert(lsfg_copy_eligible(1,1,1,1,100,100,1000,800,2880,1620));
    assert(!lsfg_copy_eligible(0,1,1,1,0,0,2880,1620,2880,1620));
    assert(!lsfg_copy_eligible(1,0,1,1,0,0,2880,1620,2880,1620));
    assert(!lsfg_copy_eligible(1,1,0,1,0,0,2880,1620,2880,1620));
    assert(!lsfg_copy_eligible(1,1,1,0,0,0,2880,1620,2880,1620));
    assert(!lsfg_copy_eligible(1,1,1,1,-1,0,1,1,2880,1620));
    assert(!lsfg_copy_eligible(1,1,1,1,0,-1,1,1,2880,1620));
    assert(!lsfg_copy_eligible(1,1,1,1,0,0,0,1,2880,1620));
    assert(!lsfg_copy_eligible(1,1,1,1,1,0,2880,1620,2880,1620));
    assert(!lsfg_copy_eligible(1,1,1,1,0,1,2880,1620,2880,1620));
    assert(!lsfg_copy_eligible(1,1,1,1,INT32_MAX,0,INT32_MAX,1,2880,1620));
    puts("t_android_lsfg_copy_plan: ok");
    return 0;
}
