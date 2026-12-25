// FG-V8: experimental source-time phase correction using immutable LSFG slots.
// This is not full temporal resampling: every real frame is still presented.
// The source clock is the guest's present reservation time, not simulation time.
#pragma once
#include <math.h>
#include <stdint.h>
typedef struct {
    uint64_t previous_ns;
    double error;       // previous real timestamp - its nominal output timestamp
    unsigned slots;
} vkfg_phase;
typedef struct {
    unsigned slot;
    double alpha, ideal, dt, error, midpoint_error, selected_error;
    int valid, reset;
} vkfg_phase_out;
// The existing triangular generation-slot layout:
// 0: 1/2; 1,2: 1/3,2/3; 3,4,5: 1/4,1/2,3/4.
// All are usable for output zero; no descriptors or UBOs need changing.
static inline double vkfg_phase_alpha(unsigned slot) {
    switch (slot) {
        case 1: return 1.0/3.0;
        case 2: return 2.0/3.0;
        case 3: return 0.25;
        case 5: return 0.75;
        default: return 0.5;
    }
}
static inline void vkfg_phase_reset(vkfg_phase *p) { *p = (vkfg_phase){0}; }
static inline vkfg_phase_out vkfg_phase_step(vkfg_phase *p, uint64_t source_ns,
                                              double hold, unsigned slots, unsigned ng, int ready) {
    vkfg_phase_out o = { .alpha = 0.5, .ideal = 0.5 };
    if (!slots || !source_ns || !(hold > 0) || !isfinite(hold) || ng > 1 || !ready) {
        vkfg_phase_reset(p); o.reset = 1; return o;
    }
    uint64_t prev = p->previous_ns;
    double dt = source_ns > prev && prev ? (double)(source_ns - prev) / 1e9 : 0.0;
    if (p->slots != slots || dt < hold * 0.5 || dt > hold * 3.0 ||
        fabs(p->error) > hold) {
        *p = (vkfg_phase){ .previous_ns = source_ns, .slots = slots };
        o.reset = 1; return o;
    }
    o.dt = dt; o.error = p->error;
    if (ng == 1) {
        o.ideal = (hold - p->error) / dt;
        // Never extrapolate. Limit adjustment to existing quarter-to-three-
        // quarter slots; prefer midpoint in a tie, no dynamic UBO writes.
        double best = fabs(o.ideal - 0.5);
        const unsigned candidates[] = {1, 2, 3, 5};
        for (unsigned i = 0; i < sizeof candidates / sizeof candidates[0]; i++) {
            double a = vkfg_phase_alpha(candidates[i]), e = fabs(o.ideal - a);
            if (e + 1e-9 < best) { best = e; o.slot = candidates[i]; o.alpha = a; }
        }
        o.midpoint_error = fabs(p->error + dt * 0.5 - hold);
        o.selected_error = fabs(p->error + dt * o.alpha - hold);
        o.valid = 1;
    }
    p->previous_ns = source_ns;
    p->error += dt - (ng + 1) * hold;
    // Do not preserve unbounded phase debt after hitches or rate transitions.
    if (fabs(p->error) > hold) { p->error = 0; o.reset = 1; }
    return o;
}
