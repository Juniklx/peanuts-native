// BOTW vertex CB3. Replay thread only, no retained guest or scratch pointers.
#pragma once
#include <stdatomic.h>
#include "vka_ub_defer.h"

enum { CB100_SIZE = 65536 };
static int mode100, disabled100;
static uint64_t serial100;
static struct {
    uint64_t attempts, direct, partial, full, skipped, small, rejected, remap;
    uint64_t checked, mismatch, samples, base, overlay;
} cb100;

// Queue entries are only hints. The authoritative newest-first GW walk must
// prove the entire hole covered before this shadow is visible to a caller.
static inline void hole100(const vka_ub_q *queue, uint64_t addr, uint64_t *start, uint64_t *end) {
    uint64_t limit = addr + CB100_SIZE;
    *start = *end = addr;
    for (int i = queue->n - 1; i >= 0 && i >= queue->n - 8; --i) {
        const vka_ub_ent *e = queue->e + i;
        if (e->dst >= limit || e->n > UINT64_MAX - e->dst) continue;
        uint64_t lo = e->dst > addr ? e->dst : addr;
        uint64_t hi = e->dst + e->n < limit ? e->dst + e->n : limit;
        if (hi > lo && hi - lo > *end - *start) { *start = lo; *end = hi; }
    }
}

// Called exclusively after a full direct V83 placement and a V96 overlap.
// A zero result requires the ordinary full resolver, even after partial writes.
static int read100(const vka_ub_q *queue, uint64_t addr, uint8_t *out,
                   const _Atomic uint64_t *epoch, uint64_t gen, int sample) {
    static uint8_t reference[CB100_SIZE];
    if (disabled100 || !gen || !epoch || !addr || addr > UINT64_MAX - CB100_SIZE) return 0;
    ++cb100.attempts;
    uint64_t lo, hi;
    hole100(queue, addr, &lo, &hi);
    if (hi - lo < 64) { ++cb100.small; lo = hi = addr; }
    if (atomic_load_explicit(epoch, memory_order_acquire) != gen) { ++cb100.remap; return 0; }
    uint64_t t = sample ? cntvct() : 0;
    // Same direct placement as vka_cpu_read_gpu. No lookup of virtual pools.
    if (lo > addr) memcpy(out, (const void *)(uintptr_t)addr, lo - addr);
    if (hi < addr + CB100_SIZE)
        memcpy(out + (hi - addr), (const void *)(uintptr_t)hi, addr + CB100_SIZE - hi);
    uint64_t mid = sample ? cntvct() : 0;
    if (!vka_tex_gw_overlay100(addr, CB100_SIZE, out, lo, hi)) { ++cb100.rejected; return 0; }
    uint64_t end = sample ? cntvct() : 0;
    if (atomic_load_explicit(epoch, memory_order_acquire) != gen) { ++cb100.remap; return 0; }
    // Check the first eight successes and a periodic sample, or every result in mode 2.
    uint64_t seq = serial100++;
    int check = mode100 == 2 || seq < 8 || !(seq % 1021);
    if (check) {
        if (!vka_tex_gw_read(addr, CB100_SIZE, reference)) { ++cb100.rejected; return 0; }
        ++cb100.checked;
        if (memcmp(reference, out, CB100_SIZE)) {
            ++cb100.mismatch;
            disabled100 = 1;
            return 0;
        }
        if (atomic_load_explicit(epoch, memory_order_acquire) != gen) { ++cb100.remap; return 0; }
    }
    ++cb100.direct;
    cb100.partial += hi > lo && hi - lo < CB100_SIZE;
    cb100.full += hi - lo == CB100_SIZE;
    // Checked calls still performed a complete reference read.
    if (!check) cb100.skipped += hi - lo;
    if (sample) {
        ++cb100.samples;
        cb100.base += mid - t;
        cb100.overlay += end - mid;
    }
    return 1;
}
