#include <assert.h>
#include <stdio.h>
#include "../../engine/gfx/vk_android/vka_crash64.h"
int main(void) {
    assert(!crash64_due(500,0,0,0));
    assert(!crash64_due(500,500,0,0));
    assert(crash64_due(501,500,0,0));
    assert(!crash64_due(503,500,0,0));
    assert(!crash64_due(740,739,501,1));
    assert(crash64_due(741,740,501,29));
    assert(!crash64_due(741,740,501,30));
    crash64_group g[CRASH64_MAX];
    unsigned n = 0;
    char names[CRASH64_MAX][16];
    assert(!crash64_add(g,&n,"",1,1,1));
    assert(!crash64_add(g,&n,"multi",2,1,1));
    assert(!crash64_add(g,&n,"copy",0,1,1));
    for (unsigned i=0;i<CRASH64_MAX;++i) {
        snprintf(names[i],16,"pass%u",i);
        assert(crash64_add(g,&n,names[i],1,8,1.5));
    }
    assert(!crash64_add(g,&n,"overflow",1,8,1.0));
    assert(crash64_add(g,&n,"pass0",1,5,0.5));
    assert(n==CRASH64_MAX && g[0].ms==2.0 && g[0].count==2 && g[0].draws==13);
    return 0;
}
