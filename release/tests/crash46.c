#include <assert.h>
#include "../../engine/gfx/vk_android/vka_crash46.h"
#include "../../engine/gfx/vk_android/vka_crash49.h"
#include "../../engine/gfx/vk_android/vka_crash51.h"
int main(void) {
    crash63_key a63 = {10,20,30,40,50,60}, b63 = {10,20,31,40,50,60};
    assert(crash63_reuse(a63,b63,1,1,0));
    assert(!crash63_reuse(a63,b63,0,1,0));
    assert(!crash63_reuse(a63,b63,1,0,0));
    assert(!crash63_reuse(a63,b63,1,1,1));
#define MISS63(field) do { crash63_key c = b63; ++c.field; assert(!crash63_reuse(a63,c,1,1,0)); } while (0)
    MISS63(frame); MISS63(pass); MISS63(walk); MISS63(serial); MISS63(version); MISS63(id);
#undef MISS63
    for (unsigned q = 4; q <= 8; ++q)
        for (unsigned i = 0; i < 6; ++i) {
            assert(crash62_budget(q,i,0) == (i < 2));
            assert(crash62_budget(q,i,1) == (i < (q == 5 ? 3u : 2u)));
            assert(crash62_budget(q,i,2) == (i < 2));
        }
    assert(crash59_reader(0x513b3ecfcd04da99ULL,1,8,1));
    assert(crash59_reader(0x7cd8694964f9f97eULL,1,8,1));
    assert(crash59_reader(0x49addb0c7f23176fULL,1,8,1));
    assert(crash59_reader(0xec7765177d3604eaULL,1,8,1));
    assert(!crash59_reader(0,1,8,1));
    assert(!crash59_reader(0x49addb0c7f23176fULL,5,8,1));
    assert(crash59_reader(0x49addb0c7f23176fULL,1,6,1));
    assert(!crash59_reader(0x49addb0c7f23176fULL,1,8,2));
    assert(!crash59_reader(0x49addb0c7f23176fULL,1,8,0));
    assert(crash55_retry(0xec7765177d3604eaULL,8,1280,720,44,8,1,0,1,1));
    assert(crash55_retry(1,8,1280,720,44,8,1,1,1,1));
    assert(!crash55_retry(0xec7765177d3604eaULL,8,1280,720,44,8,1,0,1,0));
    assert(!crash55_retry(0,8,1280,720,44,8,1,0,1,1));
    assert(!crash55_retry(1,8,1280,720,44,8,1,2,1,1));
    assert(!crash55_retry(1,8,1280,720,44,8,0,0,1,1));
    assert(!crash55_retry(1,8,1280,720,130,8,1,0,1,1));
    assert(crash55_retry(1,6,1280,720,44,8,1,0,1,1));
    assert(!crash55_retry(1,8,1280,720,44,12,1,0,1,1));
    assert(!crash55_retry(1,8,640,720,44,8,1,0,1,1));
    assert(crash55_retry(0x49addb0c7f23176fULL,8,1280,720,44,8,1,1,1,0));
    assert(!crash55_retry(0x49addb0c7f23176fULL,8,1280,720,44,8,1,0,0,0));
    assert(!crash55_retry(0x49addb0c7f23176fULL,8,1280,720,44,8,1,2,1,0));
    assert(!crash55_retry(0x49addb0c7f23176fULL,8,1280,720,74,8,1,0,1,0));
    assert(!crash55_retry(0x49addb0c7f23176fULL,8,1280,720,44,8,0,0,1,0));
    assert(!crash55_retry(0,8,1280,720,44,8,1,0,1,0));
    assert(crash55_retry(0x513b3ecfcd04da99ULL,8,1280,720,44,8,1,0,0,0));
    assert(!crash55_retry(0,8,1280,720,44,8,1,0,0,0));
    assert(crash55_retry(0x513b3ecfcd04da99ULL,6,1280,720,44,8,1,0,0,0));
    assert(!crash55_retry(0x513b3ecfcd04da99ULL,8,640,720,44,8,1,0,0,0));
    assert(!crash55_retry(0x513b3ecfcd04da99ULL,8,1280,360,44,8,1,0,0,0));
    assert(!crash55_retry(0x513b3ecfcd04da99ULL,8,1280,720,130,8,1,0,0,0));
    assert(!crash55_retry(0x513b3ecfcd04da99ULL,8,1280,720,44,12,1,0,0,0));
    assert(!crash55_retry(0x513b3ecfcd04da99ULL,8,1280,720,44,8,0,0,0,0));
    assert(!crash55_retry(0x513b3ecfcd04da99ULL,8,1280,720,44,8,1,2,0,0));
    assert(crash54_match(0x061ad591fc3baeeeULL,5,14,8));
    assert(!crash54_match(0x061ad591fc3baeefULL,5,14,8));
    assert(!crash54_match(0x061ad591fc3baeeeULL,1,14,8));
    assert(!crash54_match(0x061ad591fc3baeeeULL,5,13,8));
    assert(crash54_match(0x061ad591fc3baeeeULL,5,14,6));
    assert(crash60_source(5,1600,900));
    assert(!crash60_source(5,1920,1080));
    assert(!crash60_source(5,1600,720));
    assert(!crash60_source(5,1280,900));
    assert(!crash60_source(6,1600,900));
    assert(crash55_retry(1,5,1280,720,44,8,1,1,1,1));
    assert(!crash55_retry(1,5,1280,720,44,8,0,0,1,1));
    assert(!crash59_reader(0x49addb0c7f23176fULL,1,5,2));
    assert(crash60_source(6,1920,1080));
    assert(crash60_source(8,2560,1440));
    assert(!crash60_source(6,2560,1440));
    assert(!crash60_source(8,1920,1080));
    assert(!crash60_source(6,1920,720));
    assert(!crash60_source(6,1280,1080));
    for (unsigned q = 0; q <= 12; ++q) {
        int supported = q == 5 || q == 6 || q == 8;
        assert(crash54_match(0x061ad591fc3baeeeULL,5,14,q) == supported);
        assert(crash55_retry(0x513b3ecfcd04da99ULL,q,1280,720,44,8,1,0,0,0) == supported);
        assert(!crash55_retry(1,q,1280,720,44,8,1,2,1,1));
        assert(crash59_reader(0x49addb0c7f23176fULL,1,q,1) == supported);
        for (unsigned mask = 0; mask < 64; ++mask)
            for (unsigned slot = 0; slot <= 8; ++slot) {
                float expected = q == 5 ? 1.25f : q == 6 ? 1.5f : 2.f;
                assert(crash54_scale(mask,slot,q) ==
                       (supported && ((mask * 2u) & (1u << slot)) ? expected : 1.f));
            }
    }
    assert(crash52_candidate(1,1280,720,77,12,130,1,1,1));
    assert(!crash52_candidate(6,1280,720,77,12,130,1,1,1));
    assert(!crash52_candidate(1,1920,720,77,12,130,1,1,1));
    assert(!crash52_candidate(1,1280,1080,77,12,130,1,1,1));
    assert(!crash52_candidate(1,1280,720,122,12,130,1,1,1));
    assert(!crash52_candidate(1,1280,720,77,8,130,1,1,1));
    assert(!crash52_candidate(1,1280,720,77,12,126,1,1,1));
    assert(!crash52_candidate(1,1280,720,77,12,130,2,1,1));
    assert(!crash52_candidate(1,1280,720,77,12,130,1,2,1));
    assert(!crash52_candidate(1,1280,720,77,12,130,1,1,4));
    assert(crash53_candidate(1,1280,720,9,12,130,1,1,1));
    assert(!crash53_candidate(6,1280,720,9,12,130,1,1,1));
    assert(!crash53_candidate(1,1920,720,9,12,130,1,1,1));
    assert(!crash53_candidate(1,1280,1080,9,12,130,1,1,1));
    assert(!crash53_candidate(1,1280,720,77,12,130,1,1,1));
    assert(!crash53_candidate(1,1280,720,9,8,130,1,1,1));
    assert(!crash53_candidate(1,1280,720,9,12,126,1,1,1));
    assert(!crash53_candidate(1,1280,720,9,12,130,2,1,1));
    assert(!crash53_candidate(1,1280,720,9,12,130,1,2,1));
    assert(!crash53_candidate(1,1280,720,9,12,130,1,1,4));
    assert(crash51_candidate(6,1280,720,122,12,130,1,1,1));
    assert(!crash51_candidate(1,1280,720,122,12,130,1,1,1));
    assert(!crash51_candidate(6,1280,720,122,8,130,1,1,1));
    assert(!crash51_candidate(6,1280,720,122,12,130,1,2,1));
    assert(!crash51_candidate(6,1280,720,122,12,130,1,1,4));
    assert(!crash51_candidate(6,1280,720,122,12,126,1,1,1));
    assert(crash51_flags(12,4,1,1)==8);
    assert(crash51_flags(12,4,1,0)==12);
    assert(crash51_flags(12,4,0,1)==12);
    assert(crash50_clear(1,255,0,0,1));
    assert(!crash50_clear(0,255,0,0,1));
    assert(!crash50_clear(1,15,0,0,1));
    assert(!crash50_clear(1,255,1,0,1));
    crash50_scope mask = {3812,1525,23038,1};
    assert(crash50_use(&mask,3812,1525,23038,0,1));
    assert(!crash50_use(&mask,3812,1525,23038,1,1));
    assert(!crash50_use(&mask,3812,1525,23038,0,0));
    assert(!crash50_use(&mask,3813,1525,23038,0,1));
    assert(!crash50_use(&mask,3812,1527,23038,0,1));
    assert(!crash50_use(&mask,3812,1525,56457,0,1));
    mask.valid = 0;
    assert(!crash50_use(&mask,3812,1525,23038,0,1));
    assert(crash49_pair(1,1280,720,0x25,9,1280,720,0x35,8));
    assert(!crash49_pair(6,1280,720,0x25,9,1280,720,0x35,8));
    assert(!crash49_pair(1,1280,720,0x25,8,1280,720,0x35,8));
    assert(!crash49_pair(1,1280,720,0x25,9,960,540,0x35,8));
    assert(!crash49_pair(1,1280,720,0x25,9,1280,720,0x3f,8));
    assert(crash49_color_only(0,0));
    assert(!crash49_color_only(1,0));
    assert(!crash49_color_only(0,1));
    assert(!crash49_color_only(1,1));
    crash47_hold h = {0};
    assert(crash47_depth(1280,720,130,8));
    assert(!crash47_depth(1280,720,122,12));
    assert(!crash47_depth(1280,720,130,9));
    assert(!crash47_depth(1920,1080,130,8));
    for (unsigned f=3749; f<=3817; ++f) {
        unsigned id=1523+2*(f%3);
        crash47_note(&h,f,id);
        assert(crash47_delay(&h,f,id)==12);
        assert(!crash47_delay(&h,f,id+2));
        assert(!crash47_delay(&h,f+1,id));
        assert(h.until==f+12);
    }
    assert(h.until < 4115);
    for (unsigned f=5661; f<=5663; ++f) crash47_note(&h,f,1523+2*(f%3));
    assert(h.until==5675);
    crash47_note(&h,5675,1523);
    assert(h.delay==60);
    crash47_note(&h,h.until,1523);
    assert(h.delay==300);
    crash47_note(&h,h.until+120,1523);
    assert(h.delay==12);
    crash48_group g = {0};
    h = (crash47_hold){0};
    for (unsigned f=29148; f<=29150; ++f) {
        unsigned id = 1523+2*(f-29148);
        crash47_note(&h,f,id);
        crash48_changed(&g,id,0);
    }
    assert(g.count==3 && !crash48_release(&g,&h,29154));
    crash47_note(&h,29329,1525);
    for (unsigned id=1523; id<=1527; id+=2) crash48_changed(&g,id,1);
    assert(!g.count);
    crash47_note(&h,29407,1523);
    crash48_changed(&g,1523,0);
    crash48_changed(&g,1523,0);
    crash47_note(&h,29408,1525);
    crash48_changed(&g,1525,0);
    assert(g.count==2 && h.until==29468);
    assert(!crash48_release(&g,&h,29409));
    assert(crash48_release(&g,&h,29410) && h.until==29410);
    crash48_changed(&g,1523,1);
    crash47_note(&h,29412,1525);
    assert(crash48_release(&g,&h,29414));
    crash47_note(&h,29416,1525);
    assert(!crash48_release(&g,&h,29418));
    assert(crash48_release(&g,&h,29530));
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
