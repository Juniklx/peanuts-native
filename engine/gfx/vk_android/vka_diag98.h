// Replay-thread counters. Only distinct shader keys use table space.
// Overflow is reported, and never affects the interval totals.
#pragma once
#include <stdint.h>

typedef struct { uint64_t key, attempts, copies, bytes, memo, blocked; } shader98;
enum { CAP98 = 256 };
typedef struct {
    uint64_t attempts, copies, bytes, memo, failed, blocked, overflow;
    uint64_t flags[8], dry, start, join, solo;
    uint64_t probes, overlap, builds, build, incremental;
    uint64_t images, scan, prepare, rest, sets, writes, push, other, candidate_other;
    shader98 table[CAP98];
} counters98;

static inline void note98(counters98 *s, unsigned mask, uint64_t key, int ok,
                          uint64_t bytes, int blocked) {
    ++s->attempts;
    s->failed += !ok;
    s->memo += ok && !bytes;
    s->copies += bytes != 0;
    s->bytes += bytes;
    s->blocked += blocked;
    s->dry += mask & 1;
    for (unsigned i = 0; i < 8; ++i) s->flags[i] += (mask >> i) & 1;
    unsigned slot = (unsigned)((key ^ (key >> 32)) * 2654435761u) >> 24;
    for (unsigned i = 0; i < 8; ++i) {
        shader98 *h = &s->table[(slot + i) % CAP98];
        if (h->attempts && h->key != key) continue;
        h->key = key;
        ++h->attempts;
        h->copies += bytes != 0;
        h->bytes += bytes;
        h->memo += ok && !bytes;
        h->blocked += blocked;
        return;
    }
    ++s->overflow;
}
