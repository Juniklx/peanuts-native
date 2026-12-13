#include "../../gfx/vk_android/vka_fg_present_ids.h"
#include <assert.h>
#include <stdio.h>
int main(void) {
    vkfg_ids s = {0};
    uint32_t a = vkfg_id_issue(&s, 123, 0, 100), b = vkfg_id_issue(&s, 0, 1, 117);
    assert(a && b && a != b);
    vkfg_id_result(&s, a, 1); vkfg_id_result(&s, b, 1);
    const vkfg_id_entry *e = vkfg_id_report(&s, a, 100, 17);
    assert(e && e->ticket == 123 && !e->generated);
    e = vkfg_id_report(&s, b, 117, 17);
    assert(e && !e->ticket && e->generated && s.gaps[0] == 1);
    assert(!vkfg_id_report(&s, b, 117, 17) && s.duplicate == 1);
    uint32_t c = vkfg_id_issue(&s, 124, 0, 134);
    vkfg_id_result(&s, c, 0);
    assert(s.failed[0] == 1 && !vkfg_id_report(&s, c, 134, 17));
    uint32_t missing = vkfg_id_issue(&s, 0, 1, 151);
    vkfg_id_result(&s, missing, 1);
    assert(!vkfg_id_report(&s, missing, 0, 17) && s.zero_time == 1);
    for (unsigned i = 0; i < VKFG_ID_RING; i++) vkfg_id_issue(&s, 125 + i, 0, 0);
    assert(s.expired[1] == 1 && s.pending[1] == 0 && !vkfg_id_report(&s, missing, 151, 17));
    vkfg_ids_reset(&s); s.next = UINT32_MAX - 1;
    assert(vkfg_id_issue(&s, 1, 0, 0) == UINT32_MAX);
    assert(vkfg_id_issue(&s, 2, 0, 0) == 1);
    assert(!s.accepted[0] && !s.reported[1]);
    vkfg_ids_reset(&s);
    uint64_t ts=1000000000ull;
    for(unsigned i=0;i<=100;i++) {
        if(i) ts += i==100 ? 150000000ull : i>=96 ? 33000000ull : 16666667ull;
        uint32_t id=vkfg_id_issue(&s,i+1,0,ts);
        vkfg_id_result(&s,id,1);
        assert(vkfg_id_report(&s,id,ts,8333333));
    }
    assert(s.window_count==100 && s.window_max_ns==150000000ull);
    assert(vkfg_id_gap_percentile_ms(&s,95)==17);
    assert(vkfg_id_gap_percentile_ms(&s,99)==33);
    assert(vkfg_id_gap_percentile_ms(&s,100)==100);
    vkfg_id_gap_window_reset(&s);
    assert(!s.window_count && !s.window_max_ns && !vkfg_id_gap_percentile_ms(&s,99));
    assert(s.reported[0]==101 && s.last_actual==ts);
    assert(!s.window_adjacent && !s.window_long_adjacent && !s.window_nonadjacent && !s.window_long_nonadjacent);
    vkfg_ids_reset(&s);
    s.next = UINT32_MAX - 1;
    for (unsigned i=0; i<5; ++i) {
        uint32_t id=vkfg_id_issue(&s,0,i%2,0);
        vkfg_id_result(&s,id,1);
    }
    assert(vkfg_id_report(&s,UINT32_MAX,100,10));
    assert(vkfg_id_report(&s,1,110,10));
    assert(s.window_adjacent==1 && s.window_long_adjacent==0);
    vkfg_id_gap_window_reset(&s);
    assert(vkfg_id_report(&s,2,130,10));
    assert(vkfg_id_report(&s,4,150,10));
    assert(vkfg_id_report(&s,3,140,10));
    assert(s.old_order==1 && s.last_actual_id==4);
    assert(s.window_adjacent==1 && s.window_long_adjacent==1);
    assert(s.window_nonadjacent==1 && s.window_long_nonadjacent==1);
    puts("t_android_fg_present_ids: ok"); return 0;
}
