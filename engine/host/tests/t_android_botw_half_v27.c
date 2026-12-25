#include "../../gfx/vk_android/vka_botw_half_v27.h"
#include <assert.h>
#include <stdio.h>

int main(void) {
    for (unsigned q = 0; q <= 10; ++q) {
        assert(vk27_enabled("1", q) == (q == 5 || q == 6 || q == 8));
        assert(!vk27_enabled(NULL,q) && !vk27_enabled("0",q) && !vk27_enabled("10",q));
    }
    unsigned candidates = 0;
    for (unsigned w = 1; w <= 2048; ++w) {
        unsigned h = w * 9 / 16;
        int ok = w == 640 || w == 680 || w == 720 || w == 760 || w == 800;
        assert(vk27_array(1,1,w,h,2,1,0,8) == ok);
        assert(vk27_array(1,1,w,h,1,0,1,0) == ok);
        assert(!vk27_array(1,1,w,h+1,2,1,0,8));
        candidates += ok;
    }
    assert(candidates == 5);
    assert(!vk27_array(0,1,800,450,2,1,0,8));
    assert(!vk27_array(1,0,800,450,2,1,0,8));
    assert(!vk27_array(1,1,800,450,1,1,0,8));
    assert(!vk27_array(1,1,800,450,2,0,1,0));
    assert(!vk27_array(1,1,800,450,2,1,0,9));
    assert(!vk27_array(1,1,800,450,2,0,0,8));
    assert(!vk27_array(1,1,800,450,6,1,0,8));
    assert(vk27_read_ok(1,0,1,1) && vk27_read_ok(2,0,2,2));
    assert(vk27_read_ok(2,0,1,1) && vk27_read_ok(2,1,1,1));
    assert(!vk27_read_ok(2,1,2,2) && !vk27_read_ok(2,0,1,2));
    assert(!vk27_read_ok(2,UINT32_MAX,1,1) && !vk27_read_ok(2,0,0,0));
    puts("FG-V27 half-size array eligibility and read ranges passed");
    return 0;
}
