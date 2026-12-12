// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stdint.h>
// Equivalent to the original two modulo tests for every positive alignment.
// Vulkan normally supplies power-of-two alignment; retain modulo fallback.
static inline int v21_aligned(uint64_t addr, uint64_t off, uint64_t align) {
    if (!align) return 0;
    if (!(align & (align - 1))) return !((addr | off) & (align - 1));
    return !(addr % align) && !(off % align);
}
