#include <assert.h>
#include "../../dm/gfx/vk_android/vka_crash46.h"
int main(void) {
    crash46_state s = {0};
    assert(crash46_window(1280,720,37,9));
    assert(!crash46_window(1280,720,130,8));
    assert(!crash46_window(1280,720,37,8));
    assert(!crash46_window(1920,1080,37,9));
    assert(!crash46_down(&s,1,0,0,1));
    assert(!crash46_down(&s,1,0,1,0));
    for (int i=0;i<3;i++) {
        int id=1523+2*i, f=8416+i;
        assert(crash46_down(&s,id,f,1,1)==6);
        assert(crash46_wait(&s,id,f+5));
        assert(!crash46_wait(&s,id,f+6));
    }
    assert(!crash46_down(&s,4,8420,1,1));
    assert(crash46_down(&s,1523,8422,1,1)==60);
    assert(crash46_down(&s,1523,8482,1,1)==300);
    assert(!crash46_down(&s,1523,8782,1,1));
}
