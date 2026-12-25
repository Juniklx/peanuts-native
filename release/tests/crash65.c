#include <assert.h>
#include "../../engine/gfx/vk_android/vka_crash65.h"
int main(void) {
    assert(crash65_target(6,1920,1080,1,122,130,130));
    assert(!crash65_target(5,1600,900,1,122,130,130));
    assert(!crash65_target(8,2560,1440,1,122,130,130));
    assert(!crash65_target(6,1920,1080,6,122,130,130));
    assert(!crash65_target(6,1920,1080,1,44,130,130));
    assert(!crash65_target(6,1920,1080,1,122,130,0));
    for (unsigned a=0; a<=9; ++a)
        for (unsigned b=0; b<=9; ++b)
            for (unsigned c=0; c<=9; ++c) {
                assert(crash65_mask(0,a,b,c)==0);
                assert(crash65_mask(0xa5,a,b,c)==((a==1 && b==1 && c==1) ? 0u : 0xa5u));
            }
    return 0;
}
