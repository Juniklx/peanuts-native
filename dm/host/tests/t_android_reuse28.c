#include "../../gfx/vk_android/vka_reuse28.h"
#include <assert.h>
#include <stdio.h>
#define MB (1ull << 20)
int main(void) {
    vk28_pool p = {0}; uint64_t old[VK28_N];
    assert(!vk28_put(&p,1,2,4*MB));
    for (unsigned q=0; q<=9; q++)
        for (unsigned w=1; w<4096; w++) {
            int yes = (q==5 || q==6 || q==8) && (w==1280 || w==1360 || w==1440 || w==1520 || w==1600);
            assert(vk28_target(q,w,w*9/16,4*MB)==yes);
            assert(!vk28_target(q,w,w*9/16+1,6*MB));
        }
    assert(!vk28_target(6,1600,900,4*MB-1) && !vk28_target(6,1600,900,24*MB+1));
    assert(!vk28_trim(&p,60,100*MB,old) && p.limit==VK28_CAP);
    assert(vk28_put(&p,1,2,16*MB) && vk28_put(&p,2,3,16*MB));
    assert(!vk28_take(&p,2,15*MB) && !vk28_take(&p,1,16*MB));
    assert(vk28_take(&p,2,16*MB)==1 && !vk28_take(&p,2,16*MB));
    assert(vk28_put(&p,3,2,24*MB) && vk28_put(&p,4,2,24*MB));
    assert(p.bytes==64*MB && !vk28_put(&p,5,1,4*MB));
    assert(!vk28_trim(&p,179,VK28_CAP,old));
    assert(vk28_trim(&p,180,VK28_CAP,old)==3 && !p.n && !p.bytes);
    for(int i=0;i<VK28_N;i++)assert(vk28_put(&p,i+1,0,4*MB));
    assert(!vk28_put(&p,13,0,4*MB));
    assert(vk28_trim(&p,181,8*MB,old)==10 && p.bytes==8*MB);
    assert(vk28_trim(&p,182,0,old)==2 && !p.bytes);
    assert(!vk28_put(&p,1,0,4*MB));
    puts("FG-V28 cache eligibility, ownership transfer, budget and expiry passed");
}
