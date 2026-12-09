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
    puts("t_android_fg_present_ids: ok"); return 0;
}
