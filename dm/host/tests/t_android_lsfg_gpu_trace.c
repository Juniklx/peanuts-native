#include "../../gfx/vk_android/lsfg/lsfg_gpu_trace.h"
#include <assert.h>
#include <stdio.h>
int main(void) {
    assert(lsfg_tick_delta(100,130,64)==30);
    assert(lsfg_tick_delta(UINT64_MAX-3,2,64)==6);
    assert(lsfg_tick_delta(250,3,8)==9);
    assert(lsfg_tick_delta(UINT64_C(0xffffffff),0,32)==1);
    assert(lsfg_tick_delta(UINT64_C(0xfffa),UINT64_C(0x10003),8)==9);
    assert(lsfg_tick_delta(1,2,0)==0 && lsfg_tick_delta(1,2,65)==0);
    // Start, input sync, copy, mip/alpha/beta, up to three full unpaired generations
    // (7 gamma + 3 delta + 1 generate each), final marker.
    assert(6+3*11+1<=LSFG_T_MAX);
    // V15 adds at most one timestamp per generation (3 total).
    assert(6+3*12+1<=LSFG_T_MAX);
    // V20: classification, correction and optional diagnostic copy boundaries.
    assert(6+3*15+1<=LSFG_T_MAX);
    assert(LSFG_T_OCC_MASK!=LSFG_T_OCC_APPLY && LSFG_T_OCC_AB!=LSFG_T_OCC_MASK);
    puts("t_android_lsfg_gpu_trace: ok");
    return 0;
}
