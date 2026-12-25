#include "../../gfx/vk_android/vka_fg_phase.h"
#include <assert.h>
#include <stdio.h>
int main(void) {
    const double hold = 1.0/60;
    vkfg_phase p = {0}; uint64_t t = 1000000000;
    vkfg_phase_out o = vkfg_phase_step(&p, t, hold, 2, 0, 1);
    assert(o.reset && !o.valid);
    t += 25000000;
    o = vkfg_phase_step(&p, t, hold, 2, 0, 1);
    assert(!o.valid && fabs(p.error - hold/2) < 1e-8);
    t += 25000000;
    o = vkfg_phase_step(&p, t, hold, 2, 1, 1);
    assert(o.valid && o.slot == 1 && fabs(o.alpha - 1.0/3) < 1e-8);
    assert(o.selected_error < 1e-8 && o.midpoint_error > 0.004);
    assert(fabs(p.error) < 1e-8);
    t += 100000000;
    o = vkfg_phase_step(&p, t, hold, 2, 1, 1);
    assert(o.reset && o.slot == 0 && !o.valid);
    t += 33333333;
    o = vkfg_phase_step(&p, t, hold, 2, 1, 1);
    assert(o.valid && o.slot == 0);
    t += 25000000;
    o = vkfg_phase_step(&p, t, hold, 1, 1, 1);
    assert(o.reset && !o.valid && p.slots == 1);
    o = vkfg_phase_step(&p, t, hold, 1, 1, 0);
    assert(o.reset && !p.previous_ns);
    o = vkfg_phase_step(&p, t, hold, 0, 1, 1);
    assert(o.reset && !p.previous_ns);
    // Exhaustively compare selection with midpoint for bounded phase error
    // and plausible real intervals. No extrapolation or invalid slot.
    for (int i=-100; i<=100; ++i) for (int j=9; j<=50; ++j) {
        p = (vkfg_phase){1000000000, i * hold / 100, 2};
        o = vkfg_phase_step(&p, 1000000000ull+j*1000000ull, hold, 2, 1, 1);
        assert(o.valid && o.alpha >= .25 && o.alpha <= .75 && o.slot < 6);
        assert(o.selected_error <= o.midpoint_error + 1e-9);
        assert(fabs(p.error) <= hold);
    }
    puts("t_android_fg_phase: ok"); return 0;
}
