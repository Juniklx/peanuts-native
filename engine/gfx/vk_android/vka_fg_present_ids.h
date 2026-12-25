// FG-V6: display IDs are separate from guest presentation tickets.
// Present-thread only. A bounded ring never attributes an expired ID to a
// newer submission; missing feedback is unknown, not a dropped frame.
#pragma once
#include <stdint.h>
#include <string.h>
enum { VKFG_ID_RING = 512 };
typedef struct {
    uint32_t id;
    uint64_t ticket, target;
    unsigned char generated, reported, accepted;
} vkfg_id_entry;
typedef struct {
    vkfg_id_entry e[VKFG_ID_RING];
    uint32_t next;
    uint64_t accepted[2], reported[2], failed[2], expired[2], pending[2];
    uint64_t unknown, duplicate, zero_time, old_order, same_refresh, gaps[4];
    uint64_t first_actual, last_actual;
    // FG-V23: a long interval between reports can include unreported presents.
    uint32_t last_actual_id;
    uint64_t window_adjacent, window_nonadjacent, window_long_adjacent, window_long_nonadjacent;
    uint64_t window_hist[101], window_count, window_sum_ns, window_max_ns;
} vkfg_ids;
static inline void vkfg_ids_reset(vkfg_ids *s) { memset(s, 0, sizeof *s); }
static inline uint32_t vkfg_id_issue(vkfg_ids *s, uint64_t ticket, int generated, uint64_t target) {
    uint32_t id = ++s->next;
    if (!id) id = ++s->next;
    vkfg_id_entry *e = &s->e[id % VKFG_ID_RING];
    if (e->accepted && !e->reported) { s->expired[e->generated]++; s->pending[e->generated]--; }
    *e = (vkfg_id_entry){id, ticket, target, !!generated, 0, 0};
    return id;
}
static inline void vkfg_id_result(vkfg_ids *s, uint32_t id, int ok) {
    vkfg_id_entry *e = &s->e[id % VKFG_ID_RING];
    if (!id || e->id != id || e->accepted) return;
    if (ok) { e->accepted = 1; s->accepted[e->generated]++; s->pending[e->generated]++; }
    else { s->failed[e->generated]++; e->id = 0; }
}
// Returns a matching entry only for a new nonzero driver actualPresentTime.
static inline const vkfg_id_entry *vkfg_id_report(vkfg_ids *s, uint32_t id, uint64_t actual, uint64_t period) {
    vkfg_id_entry *e = &s->e[id % VKFG_ID_RING];
    if (!id || e->id != id || !e->accepted) { s->unknown++; return 0; }
    if (!actual) { s->zero_time++; return 0; }
    if (e->reported) { s->duplicate++; return 0; }
    e->reported = 1; s->reported[e->generated]++; s->pending[e->generated]--;
    if (!s->first_actual || actual < s->first_actual) s->first_actual = actual;
    if (s->last_actual && actual < s->last_actual) s->old_order++;
    else if (s->last_actual && period) {
        uint64_t diff = actual - s->last_actual;
        uint64_t n = (diff + period / 2) / period;
        uint32_t expected = s->last_actual_id == UINT32_MAX ? 1u : s->last_actual_id + 1u;
        if (id == expected) {
            s->window_adjacent++;
            if (n >= 2) s->window_long_adjacent++;
        } else {
            s->window_nonadjacent++;
            if (n >= 2) s->window_long_nonadjacent++;
        }
        if (!n) s->same_refresh++;
        else s->gaps[n >= 4 ? 3 : n - 1]++;
    }
    if (s->last_actual && actual >= s->last_actual) {
        uint64_t d = actual - s->last_actual;
        uint64_t bin = d >= 100000000ull ? 100 : (d + 500000ull) / 1000000ull;
        s->window_hist[bin]++; s->window_count++;
        s->window_sum_ns += d;
        if (d > s->window_max_ns) s->window_max_ns = d;
    }
    if (actual >= s->last_actual) {
        s->last_actual = actual;
        s->last_actual_id = id;
    }
    return e;
}

// FG-V10: windowed approximate percentiles (nearest 1 ms, >=100 ms saturates).
static inline unsigned vkfg_id_gap_percentile_ms(const vkfg_ids *s, unsigned pct) {
    if (!s->window_count || !pct || pct > 100) return 0;
    uint64_t rank=(s->window_count*pct+99)/100, sum=0;
    for (unsigned i=0;i<=100;i++) {
        sum+=s->window_hist[i];
        if (sum>=rank) return i;
    }
    return 100;
}
static inline void vkfg_id_gap_window_reset(vkfg_ids *s) {
    memset(s->window_hist,0,sizeof s->window_hist);
    s->window_count=s->window_sum_ns=s->window_max_ns=0;
    s->window_adjacent = s->window_nonadjacent = 0;
    s->window_long_adjacent = s->window_long_nonadjacent = 0;
}
