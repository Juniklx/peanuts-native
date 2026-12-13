#pragma once
#include <stdint.h>

// Idle, non-dedicated, offset-zero allocations only. Never cache a VkImage,
// a view, a live zero-share, its contents or a reference to guest storage.
// Caller serializes all operations and frees displaced handles after unlocking.
#define VK28_CAP (64ull << 20)
enum { VK28_N = 12, VK28_TTL = 120 };
typedef struct { uint64_t handle, bytes, frame; uint32_t type; } vk28_slot;
typedef struct { vk28_slot slots[VK28_N]; uint64_t bytes, limit, frame; int n; } vk28_pool;

static inline int vk28_target(unsigned q, uint32_t w, uint32_t h, uint64_t size) {
    return (q == 6 || q == 8) && w >= 1280 && w <= 1600 && w % 80 == 0 &&
           h == w * 9 / 16 && size >= (4ull << 20) && size <= (24ull << 20);
}
static inline uint64_t vk28_remove(vk28_pool *p, int i) {
    vk28_slot e = p->slots[i];
    p->bytes -= e.bytes;
    p->slots[i] = p->slots[--p->n];
    return e.handle;
}
static inline uint64_t vk28_take(vk28_pool *p, uint32_t type, uint64_t size) {
    for (int i = 0; i < p->n; i++)
        if (p->slots[i].type == type && p->slots[i].bytes == size)
            return vk28_remove(p, i);
    return 0;
}
static inline int vk28_put(vk28_pool *p, uint64_t handle, uint32_t type, uint64_t size) {
    if (!handle || type >= 32 || !size || p->n >= VK28_N ||
        p->bytes >= p->limit || size > p->limit - p->bytes) return 0;
    p->slots[p->n++] = (vk28_slot){handle, size, p->frame, type};
    p->bytes += size;
    return 1;
}
static inline int vk28_trim(vk28_pool *p, uint64_t frame, uint64_t limit, uint64_t out[VK28_N]) {
    p->frame = frame;
    p->limit = limit > VK28_CAP ? VK28_CAP : limit;
    int n = 0;
    for (int i = p->n - 1; i >= 0; i--)
        if (p->bytes > p->limit || frame - p->slots[i].frame >= VK28_TTL)
            out[n++] = vk28_remove(p,i);
    return n;
}
