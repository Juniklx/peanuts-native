#include "../../gfx/vk_android/lsfg/lsfg_quality.h"
#include <assert.h>
#include <stdio.h>
int main(void) {
    assert(lsfg_ui_percent(-1)==50 && lsfg_ui_percent(101)==50);
    assert(lsfg_ui_percent(0)==0 && lsfg_ui_percent(50)==50 && lsfg_ui_percent(100)==100);
    assert(lsfg_capture_ready(900,900,1,1,0,0));
    assert(lsfg_capture_ready(900,903,1,1,0,0));
    assert(!lsfg_capture_ready(900,899,1,1,0,0));
    assert(!lsfg_capture_ready(0,900,1,1,0,0));
    assert(!lsfg_capture_ready(900,900,0,1,0,0));
    assert(!lsfg_capture_ready(900,900,1,0,0,0));
    assert(!lsfg_capture_ready(900,900,1,2,0,0));
    assert(!lsfg_capture_ready(900,900,1,1,1,0));
    assert(!lsfg_capture_ready(900,900,1,1,0,1));
    assert(lsfg_capture_pair(1,1,1,0));
    assert(!lsfg_capture_pair(0,1,1,0));
    assert(!lsfg_capture_pair(1,0,1,0));
    assert(!lsfg_capture_pair(1,1,0,0));
    assert(!lsfg_capture_pair(1,1,2,0));
    assert(!lsfg_capture_pair(1,1,1,1));
    puts("t_android_lsfg_quality: ok");
    return 0;
}
