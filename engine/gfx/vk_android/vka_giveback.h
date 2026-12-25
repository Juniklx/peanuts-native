// FG-V4: small give-back scratch helpers, independent of Vulkan.
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>

enum { VKGB_PAGE = 4096, VKGB_SMALL_MAX = 32 * 1024 };
static inline int vkgb_small_eligible(size_t n) {
    return n && n <= VKGB_SMALL_MAX && !(n % VKGB_PAGE);
}
// Copy each readable page directly into scratch once, then inspect the private
// copy (not guest memory). The caller restores only pages with nonzero data.
static inline int vkgb_save_page(void *dst, const void *src) {
    memcpy(dst, src, VKGB_PAGE);
    const unsigned char *p = dst;
    for (size_t i = 0; i < VKGB_PAGE; i += sizeof(uint64_t)) {
        uint64_t word;
        memcpy(&word, p + i, sizeof word);
        if (word) return 1;
    }
    return 0;
}
// The destination must be fresh zero-filled anonymous memory. Inaccessible
// source pages are never saved or marked. A zero page stays demand-zero.
static inline void vkgb_restore_small(void *dst, const void *scratch, size_t n, uint64_t bits) {
    for (size_t i = 0; i < n / VKGB_PAGE; i++)
        if (bits & (UINT64_C(1) << i))
            memcpy((unsigned char *)dst + i * VKGB_PAGE,
                   (const unsigned char *)scratch + i * VKGB_PAGE, VKGB_PAGE);
}
