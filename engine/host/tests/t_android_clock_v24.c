#include "../../gfx/vk_android/vka_clock_v24.h"
#include <assert.h>
#include <stdio.h>

static void check_rate(uint64_t r, unsigned hold) {
    vkclock24 s = {0};
    vkpanel panel = {0};
    vkgrid grid = {0};
    uint64_t now = 30000000000ull;
    vk24_seed(&s,r,now);
    assert(!vk24_needs_reference(&s,now));
    assert(!vk24_observe(&s,0,now));
    assert(!vk24_observe(&s,UINT64_MAX,now));
    assert(!vk24_observe(&s,1,now));
    assert(vk24_observe(&s,now,now));
    uint64_t frozen = now;
    for (int i=0; i<12; i++) {
        now += r;
        assert(!vk24_observe(&s,frozen,now));
    }
    assert(s.valid==1 && s.repeats==12 && s.rejected==15);
    assert(vk24_needs_reference(&s,now));
    assert(vk24_select(&s,&panel,now,1)==V24_NOMINAL);
    assert(panel.period==r && !s.actual.period);
    uint64_t anchor = panel.last;
    assert(vk24_select(&s,&panel,now+r,1)==V24_NOMINAL && panel.last==anchor);
    s.prediction=now+2*r;
    assert(vk24_select(&s,&panel,now,1)==V24_ANDROID);
    assert(!s.actual.period && panel.last==s.prediction);
    int late;
    uint64_t first=vkgrid_next_deadline(&grid,panel.last,panel.period,16666667,now,11000000,&late);
    assert(first && first>=now+11000000 && !late);
    uint64_t second=vkgrid_next_deadline(&grid,panel.last,panel.period,16666667,now+500000,11000000,&late);
    assert(second-first==hold*r);
    now += 1000000000;
    assert(vk24_select(&s,&panel,now,1)==V24_NOMINAL);
    uint64_t next=vkgrid_next_deadline(&grid,panel.last,r,16666667,now,11000000,&late);
    assert(late && next>=now+11000000 && next<now+11000000+r);
    for (int i=0; i<40; ++i) {
        now+=r;
        assert(vk24_observe(&s,now-r,now));
        int use=vk24_needs_reference(&s,now);
        unsigned src=vk24_select(&s,&panel,now,use);
        assert(i<32 ? src==V24_NOMINAL : src==V24_ACTUAL);
    }
    assert(panel.period==r && s.actual.period==r);
    assert(!vk24_observe(&s,now-3*r,now));
    assert(!vk24_needs_reference(&s,now));
    assert(vk24_needs_reference(&s,now+600000000));
    assert(!s.actual.period);
    assert(vk24_select(&s,&panel,now+600000000,1)==V24_NOMINAL);
    vk24_seed(&s,r==8333333 ? 16666667 : 8333333,now);
    assert(s.source==V24_WARM && !s.prediction && !s.latest);
    vk24_seed(&s,0,now);
    assert(vk24_select(&s,&panel,now,1)==V24_WARM && !panel.period);
}
int main(void) {
    check_rate(16687000,1);
    check_rate(16666667,1);
    check_rate(8333333,2);
    vkclock24 s = {0};
    vkpanel p;
    vk24_seed(&s,16687000,30000000000ull);
    assert(vk24_needs_reference(&s,30500000000ull));
    assert(vk24_select(&s,&p,30500000000ull,1)==V24_NOMINAL);
    puts("FG-V24 frozen timestamps, Android phase, nominal fallback and recovery passed");
}
