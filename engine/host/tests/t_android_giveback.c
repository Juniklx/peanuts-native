// FG-V4: compare small scratch restore with expected bytes, including skipped pages.
#include "../../gfx/vk_android/vka_giveback.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
int main(void) {
    assert(!vkgb_small_eligible(0));
    assert(!vkgb_small_eligible(4095));
    assert(!vkgb_small_eligible(VKGB_SMALL_MAX + VKGB_PAGE));
    for (size_t pages = 1; pages <= VKGB_SMALL_MAX / VKGB_PAGE; pages++) {
        size_t n = pages * VKGB_PAGE;
        assert(vkgb_small_eligible(n));
        unsigned char *src = malloc(n), *scratch = malloc(n), *dst = malloc(n), *expected = malloc(n);
        assert(src && scratch && dst && expected);
        for (unsigned mask = 0; mask < (1u << pages); mask++) {
            for (unsigned read = 0; read < (1u << pages); read++) {
                memset(src, 0, n); memset(scratch, 0xcc, n); memset(dst, 0, n); memset(expected, 0, n);
                uint64_t bits = 0;
                for (size_t i = 0; i < pages; i++) {
                    size_t off = i * VKGB_PAGE;
                    if (mask & (1u << i)) src[off + VKGB_PAGE - 1] = (unsigned char)(i + 1);
                    if (read & (1u << i)) {
                        if (vkgb_save_page(scratch + off, src + off)) bits |= UINT64_C(1) << i;
                        memcpy(expected + off, src + off, VKGB_PAGE);
                    }
                }
                assert(bits == (mask & read));
                vkgb_restore_small(dst, scratch, n, bits);
                assert(!memcmp(dst, expected, n));
            }
        }
        free(src); free(scratch); free(dst); free(expected);
    }
    puts("t_android_giveback: ok");
    return 0;
}
