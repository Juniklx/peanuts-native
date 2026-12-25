// Present thread only. Actual timestamps are the only input to panel measurement.
// A predicted Android VSYNC is a phase reference, never proof of a displayed image.
#pragma once
#include "vka_panel.h"

enum { V24_WARM, V24_ACTUAL, V24_ANDROID, V24_NOMINAL };
typedef struct {
    vkpanel actual;
    uint64_t since, progress, latest, raw, nominal, prediction, rejected, repeats, valid;
    unsigned bad_run, source;
} vkclock24;

static inline void vk24_seed(vkclock24 *s, uint64_t refresh, uint64_t now) {
    uint64_t old = s->actual.seed;
    vkpanel_seed(&s->actual, refresh);
    if (old != s->actual.seed || !s->since) {
        uint64_t r = s->actual.seed;
        *s = (vkclock24){.since = now};
        vkpanel_seed(&s->actual, r);
    }
}

// Drivers sometimes repeat one non-zero placeholder for every present.
// Keep real-time feedback separate from the request IDs and reject stale data.
static inline int vk24_observe(vkclock24 *s, uint64_t t, uint64_t now) {
    if (t && t == s->raw) s->repeats++;
    s->raw = t;
    if (!t || t <= s->latest || (t > now && t-now > 50000000ull) ||
        (now > t && now-t > 1000000000ull)) {
        s->rejected++;
        if (s->bad_run < 1000) s->bad_run++;
        return 0;
    }
    s->latest = t;
    s->valid++;
    s->bad_run = 0;
    uint64_t prev = s->actual.last;
    vkpanel_sample(&s->actual, t);
    if (s->actual.last != prev) s->progress = now;
    return 1;
}

static inline int vk24_needs_reference(vkclock24 *s, uint64_t now) {
    uint64_t ref = s->progress ? s->progress : s->since;
    if (s->bad_run >= 8 || (now >= ref && now-ref >= 500000000ull)) {
        // Drop a previously locked but frozen phase. Reacquire from fresh samples.
        if (s->actual.last) vkpanel_reset(&s->actual, 0);
        return 1;
    }
    return !s->actual.period && (s->source >= V24_ANDROID ||
            (now >= s->since && now-s->since >= 1000000000ull));
}

static inline unsigned vk24_select(vkclock24 *s, vkpanel *out, uint64_t now, int fallback) {
    *out = s->actual;
    if (out->period) return s->source = V24_ACTUAL;
    if (!fallback || !out->seed) return s->source = V24_WARM;
    out->period = out->seed;
    if (s->prediction && vkpn_absdiff(now, s->prediction) <= 100000000ull) {
        out->last = s->prediction;
        return s->source = V24_ANDROID;
    }
    // If Android has no usable timeline, keep a stable software phase. Never
    // restart at "now" for each image of a real/generated pair.
    if (!s->nominal || s->source != V24_NOMINAL) s->nominal = now;
    out->last = s->nominal;
    return s->source = V24_NOMINAL;
}
