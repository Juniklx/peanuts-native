#include "../../gfx/vk_android/vka_recover31.h"
#include "../../gfx/vk_android/vka_drs29.h"
#include <assert.h>
#include <stdio.h>

static void run(unsigned q) {
    vk31_state s={0};
    unsigned fmt[]={126,91,16,37,37,122,100,76,124,64};
    unsigned flags[]={8,8,0,8,8,8,8,0,8,8};
    unsigned depth=vk31_shape(1600,900,126,8);
    assert(depth==1 && vk31_enabled("1","1",NULL,q));
    assert(!vk31_enabled("1","1","0.95",q) && !vk31_enabled("0","1",NULL,q));
    assert(!vk31_enabled("1","0",NULL,q) && !vk31_enabled(NULL,"1",NULL,q));
    assert(!vk31_shape(1520,855,126,8) && !vk31_shape(1600,900,126,0));
    assert(!vk31_shape(1600,900,76,8) && !vk31_shape(1600,900,4,8));
    assert(!vk31_down(&s,1649,depth,0,1,0,1));
    assert(!vk31_down(&s,1649,depth,1,0,1,1));
    assert(!vk31_down(&s,1649,depth,1,0,VK31_DEPTH_READER,0));
    assert(!vk31_down(&s,1649,2,1,0,VK31_DEPTH_READER,1));
    assert(!s.mask);
    for (int i=0;i<10;i++) {
        unsigned shape=vk31_shape(1600,900,fmt[i],flags[i]);
        assert(vk31_down(&s,1649,shape,!i,!!i,i ? 0 : VK31_DEPTH_READER,1));
        assert(vk31_blocked(&s,1649,shape));
        assert(!vk31_blocked(&s,1650,shape));
        assert(!vk31_down(&s,1649,shape,0,0,0,1));
    }
    assert(s.mask==511 && s.delay==1);
    assert(!vk31_down(&s,1650,2,0,1,0,1));
    assert(vk31_down(&s,1650,depth,1,0,VK31_DEPTH_READER,1) && s.delay==8);
    assert(vk31_down(&s,1658,depth,1,0,VK31_DEPTH_READER,1) && s.delay==60);
    assert(vk31_down(&s,1718,depth,1,0,VK31_DEPTH_READER,1) && s.delay==300);
    assert(vk31_down(&s,2018,depth,1,0,VK31_DEPTH_READER,1) && s.delay==300);
    assert(vk31_down(&s,2618,depth,1,0,VK31_DEPTH_READER,1) && s.delay==1);

    vk29_trace t={0}; vk29_event e={0};
    for (int i=0;i<=60;i++) {
        int emit=vk29_begin(&t,1623+i,&e,q);
        if (i==30) assert(emit && e.summary && e.scaled==28 && e.native==1 && e.other==0 && e.absent==1 && !e.changes);
        if (i==60) assert(emit && e.summary && e.scaled==29 && e.native==0 && e.other==1 && !e.absent);
        if (i==0) continue;
        unsigned scale=i==26 ? 4 : q;
        vk29_add(&t.samples,0,1600,i==40 ? 1234 : 1600*scale/4,900*scale/4,0);
    }
}
int main(void) {
    assert(!vk31_enabled("1","1",NULL,4));
    run(5); run(6); run(8);
    puts("FG-V31 temporary fallback, retry limits and actual scene counters passed");
}
