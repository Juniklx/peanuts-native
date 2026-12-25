// pure-C frame-generation pacing math (used by vka_framegen.c and tested by engine/host/tests/t_android_fgpace.c).
// Breaks the positive feedback loop between lsfg_pacer's smoothed_interval, VK_GOOGLE_display_timing hold,
// and FIFO swapchain backpressure: when vkAcquireNextImageKHR blocks while the present thread spent no time
// waiting for the game (neither in the present queue nor on the game's GPU fence), the measured arrival interval
// is bounded by our own display pacing rather than the game's speed, so the pacer relaxes smoothed_interval
// back toward the game's unthrottled cadence.
#pragma once
#include "lsfg/lsfg.h"
#include <math.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    int warm;
    size_t ng;
    int capped;
    int throttled;
    double interval;
    double hold;
    int fixed_grid;
    int fractional, backpressure_skip, cooldown_skip;
    unsigned fractional_slots;
} vka_fg_pace_out;

// FG-V7: output cadence is distinct from physical refresh. Support target 60
// on 60/120 Hz-class panels (one/two refreshes per output), with an input
// cap capable of 60 fps. Nonintegral ratios such as 90 Hz keep legacy pacing.
static inline unsigned vka_fg_fractional_slots(int enabled, int target, double period, uint64_t rns) {
    if (!enabled || target != 60 || !rns || !(period > 0)) return 0;
    double r = (double)rns / 1e9;
    for (unsigned slots = 1; slots <= 2; slots++) {
        double output = slots * r;
        if (fabs(output * 60.0 - 1.0) <= 0.02 && period <= 1.05 * output)
            return slots;
    }
    return 0;
}
static inline int vka_fg_fractional_eligible(int enabled, int target, double period, uint64_t rns) {
    return vka_fg_fractional_slots(enabled, target, period, rns) != 0;
}

// FG-V2: only the fixed x2, two-refresh nominal cadence is eligible. In particular,
// do not quantize 29 FPS, 60 FPS on 60 Hz, target mode, or decoupled games.
static inline int vka_fg_fixed_grid(int mult, int target, double period, uint64_t rns, int decoupled) {
    double r = (double)rns / 1e9;
    return !decoupled && mult == 2 && !target && rns && fabs(period - 2.0 * r) <= 0.02 * period;
}

static inline vka_fg_pace_out vka_fg_pace_step(lsfg_pacer *pacer, uint64_t *count, uint32_t *warm_streak,
                                               size_t capacity, int mult, int target, double period, uint64_t rns,
                                               double now, size_t prev_ng, double acq_s, double game_wait_s) {
    vka_fg_pace_out o = {0};
    o.fractional_slots = vka_fg_fractional_slots(pacer->fractional_60, target, period, rns);
    o.fractional = o.fractional_slots != 0;
    if (pacer->fractional_slots != o.fractional_slots) {
        // Drop mode-specific debt, probes and smoothing, but retain the caller's
        // settings and chain input index. Rewarm before using history again.
        int decoupled = pacer->decoupled, enabled = pacer->fractional_60, grid = pacer->fixed_hold_grid, guard = pacer->fractional_guard;
        float floor = pacer->min_base, recovery = pacer->fixed_recovery_s, nominal = pacer->recovery_nominal_s;
        lsfg_pacer_reset(pacer);
        pacer->decoupled = decoupled; pacer->fractional_60 = enabled; pacer->fixed_hold_grid = grid; pacer->fractional_guard = guard;
        pacer->min_base = floor; pacer->fixed_recovery_s = recovery; pacer->recovery_nominal_s = nominal;
        *warm_streak = 0; prev_ng = 0;
    }
    pacer->fractional_slots = o.fractional_slots;
    double output_period = o.fractional ? (double)rns * o.fractional_slots / 1e9 : 0.0;
    pacer->fractional_target_hz = o.fractional ? (float)fmin(60.0, 1.0 / output_period) : 0.0f;
    // A 120 Hz panel has twice the physical refresh rate, not twice the
    // target output rate. Keep the FIFO guard's threshold in output time.
    double acq_thresh = o.fractional ? 0.5 * output_period : rns ? 0.5 * ((double)rns / 1e9) : 0.004;
    o.throttled = (prev_ng > 0 || o.fractional) && acq_s >= acq_thresh && game_wait_s < 0.002;
    double raw_iv = pacer->last_frame > 0 ? now - pacer->last_frame : 0.0;
    double deblocked = raw_iv > acq_s ? raw_iv - acq_s : 0.0;
    double cand = period > deblocked ? period : deblocked;
    // In uncapped display-interval mode (decoupled, or <=1.05 refreshes on >100 Hz panels where period is the host tick),
    // never pull smoothed_interval below 2.0 refreshes or generation will flip on/off around 1.9 refreshes (e.g. 61-62 fps / 120 Hz or 31 fps / 60 Hz).
    if (!o.fractional && rns && (pacer->decoupled || (rns < 10000000ull && period * 1e9 <= 1.05 * (double)rns)) && period * 1e9 < 1.9 * (double)rns) {
        double floor_iv = 2.0 * (double)rns / 1e9;
        if (cand < floor_iv) cand = floor_iv;
    }
    float sample_iv = o.throttled && cand > 0 ? (float)cand : 0.0f;
    lsfg_plan plan = lsfg_pacer_plan_paced(pacer, capacity, mult, target, now, sample_iv);
    uint64_t c = (*count)++;
    o.warm = plan.warm && c + 1 >= 2;
    *warm_streak = o.warm ? *warm_streak + 1 : 0;
    size_t ng = o.warm && *warm_streak >= 2 ? plan.generations : 0;
    if (ng > capacity) ng = capacity;
    if (ng && !o.fractional && rns && period > 0) {
        double gp = pacer->smoothed_interval > period ? pacer->smoothed_interval : period;
        double n = gp * 1e9 / (double)rns;   // refreshes in a game frame (60 fps on 120.46 Hz: 2.01; on 60.00 Hz: 1.00)
        size_t fit = n < 1.9 ? 0 : (size_t)(n + 0.1) - 1;
        if (ng > fit) { ng = fit; o.capped = 1; pacer->issued = ng; }   // the pacer counts what was generated (its unloaded rate is measured on frames without)
    }
    // A fractional average can fit even if two outputs do not fit this one
    // input interval. The bounded credit in lsfg_pacer schedules only missing
    // outputs; don't apply the fixed-multiplier per-input refresh cap.
    // If FIFO is already holding up the real frame, discard this opportunity
    // (and any credit), rather than trying to catch up by adding more images.
    if (o.fractional) {
        if (pacer->fractional_guard) {
            // Two consecutive FIFO-limited inputs trigger a short bounded
            // cooldown. Do not carry credit through it or increase the limit.
            // A single isolated acquire stall retains the FG-V5 behavior.
            if (o.throttled) {
                if (pacer->fractional_stall_streak < 2) pacer->fractional_stall_streak++;
                if (pacer->fractional_stall_streak >= 2) pacer->fractional_cooldown = 3;
            } else pacer->fractional_stall_streak = 0;
        } else pacer->fractional_stall_streak = pacer->fractional_cooldown = 0;
        if (ng && o.throttled) { ng = 0; o.backpressure_skip = 1; }
        if (pacer->fractional_cooldown) {
            if (ng) { ng = 0; o.cooldown_skip = 1; }
            pacer->output_credit = 0;
            if (!o.throttled) pacer->fractional_cooldown--;
        }
        if (o.throttled) pacer->output_credit = 0;
        pacer->issued = ng;
    }
    o.ng = ng;
    double interval = pacer->smoothed_interval > 0 ? pacer->smoothed_interval : period;
    if (interval < period) interval = period;
    o.interval = interval;
    if (ng) o.hold = interval / (double)(ng + 1);
    // Snap a hold slightly above a whole number of refreshes down to that whole number (e.g. 34 ms at a 30 fps frame step -> 33.3 ms),
    // and snap up only within 0.02 refresh for off-nominal panels (119.88 / 59.94 Hz) without lengthening shorter intervals (e.g. 1.86 -> 2.0).
    if (ng && rns) {
        double r = o.hold * 1e9 / (double)rns, w = floor(r), n = round(r);
        if (w >= 1.0 && r - w <= 0.15) o.hold = w * (double)rns / 1e9;
        else if (n >= 1.0 && n > r && n - r <= 0.02) o.hold = n * (double)rns / 1e9;
    }
    // At 30/60, a modest render hitch must not also stretch every queued output image.
    // Leave genuinely slow input (> 1.5 nominal periods), other display ratios and other modes alone.
    if (ng == 1 && pacer->fixed_hold_grid && vka_fg_fixed_grid(mult, target, period, rns, pacer->decoupled) &&
        interval <= 1.5 * period) {
        o.hold = (double)rns / 1e9;
        o.fixed_grid = 1;
    }
    // One OUTPUT period for every real or generated image, including
    // real-only inputs: one refresh at 60 Hz or two at 120 Hz.
    if (o.fractional) o.hold = output_period;
    return o;
}

// A fence wait in steps that stops once the GPU is hung (vka_framegen.c, as vka_present.c present_one's loop): a hung GPU on these drivers may never signal the fence
// nor report a lost device. wait(arg) is one step (vkWaitForFences with a 100 ms timeout); the result is its last one, `timeout` when the wait gave up on a hang
static inline int vka_fg_wait_bounded(int (*wait)(void *), int (*hung)(void), void *arg, int timeout) {
    int r;
    while ((r = wait(arg)) == timeout && !hung()) {}
    return r;
}
