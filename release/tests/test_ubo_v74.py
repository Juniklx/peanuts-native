"""Compare the production UBO segment probe with the generic lookup contract."""
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[2]
vk = root / "engine/gfx/vk_android"
mem = (vk / "vka_mem.c").read_text()
draw = (vk / "vka_draw.c").read_text()
code = r"""
#include <assert.h>
#include <stdint.h>
#include <stdatomic.h>
#include <stdlib.h>
#include <vulkan/vulkan_core.h>
"""
code += mem[mem.index("typedef struct { uintptr_t lo, hi; VkDeviceMemory"):mem.index("static seg_t *g_sg;")]
code += mem[mem.index("enum { NLC ="):mem.index("static __thread lcache")]
code += r"""
static lcache g_rlc;
static _Atomic(void *) g_rlc_tp;
static _Atomic uint64_t g_sg_gen;
static int g_ubo_direct74;
static uint64_t g_ubo_hits74, g_ubo_misses74;
"""
code += mem[mem.index("static inline unsigned lookup_slot("):mem.index("static const seg_t *lookup(")]
# The reference is independent of the cache index. The second range models
# a virtual mapping, which the segment probe may never translate directly.
code += r"""
static seg_t placed;
static uint64_t vka_gpu_addr_run(uint64_t a, uint64_t len, VkBuffer *buf, VkDeviceSize *off) {
    if (!len) return 0;
    if (a >= placed.lo && a < placed.hi) {
        *buf = placed.buf;
        *off = placed.boff + (a - placed.lo);
        return len > placed.hi - a ? placed.hi - a : len;
    }
    if (a >= 0x8000 && a < 0x9000) {
        *buf = 93; *off = a - 0x8000;
        return len > 0x9000-a ? 0x9000-a : len;
    }
    return 0;
}
static VkDescriptorBufferInfo resolve(uint64_t addr, uint64_t size) {
    VkBuffer b = 0;
    VkDeviceSize o = 0;
"""
start = draw.index("    uint64_t run = 0;", draw.index("static int ubo_desc("))
code += draw[start:draw.index("    if (UB.q.n && ub_overlaps(", start)]
code += r"""
    return (VkDescriptorBufferInfo){b, o, run};
}
static void check(uint64_t addr, uint64_t len, int hit) {
    uint64_t prev = g_ubo_hits74, miss = g_ubo_misses74;
    g_ubo_direct74 = 0;
    VkDescriptorBufferInfo a = resolve(addr, len);
    assert(prev == g_ubo_hits74 && miss == g_ubo_misses74);
    g_ubo_direct74 = 1;
    VkDescriptorBufferInfo b = resolve(addr, len);
    assert(g_ubo_hits74 == prev + hit && g_ubo_misses74 == miss + !hit);
    assert(a.buffer == b.buffer && a.offset == b.offset && a.range == b.range);
}
int main(void) {
    g_rlc_tp = __builtin_thread_pointer();
    g_rlc.gen = g_sg_gen = 42;
    placed = (seg_t){.lo=0x3100, .hi=0x7000, .boff=0x2100, .buf=17};
    unsigned slot = lookup_slot(placed.lo);
    check(placed.lo, 4, 0);
    g_rlc.s[slot] = placed;
    check(placed.lo, 0, 0);
    check(placed.lo, 4, 1);
    check(placed.hi-1, UINT64_MAX, 1);
    check(placed.hi, 64, 0);
    check(0x8000, 64, 0);
    for (uint64_t a=0; a<0x10000; ++a)
        check(a, (a % 8192)+1, a>=placed.lo && a<placed.hi);
    g_rlc_tp = NULL;
    check(placed.lo, 32, 0);
    g_rlc_tp = __builtin_thread_pointer();
    ++g_sg_gen;
    placed.buf = 27;
    check(placed.lo, 32, 0);
    g_rlc.gen = g_sg_gen;
    g_rlc.s[slot] = (seg_t){.lo=0x1000, .hi=0x3000, .buf=33};
    check(placed.lo, 32, 0);
    g_rlc.s[slot] = placed;
    check(placed.lo, 32, 1);
}
"""
with tempfile.TemporaryDirectory() as tmp:
    binary = Path(tmp) / "ubo"
    for flags in (["-O2"], ["-O1", "-no-pie", "-fsanitize=address,undefined",
                            "-fno-sanitize-recover=all"]):
        subprocess.run(["cc", "-std=c11", "-Wall", "-Wextra", "-Werror", *flags,
                        "-DVK_USE_64_BIT_PTR_DEFINES=0", "-I", root / "third_party/vulkan-headers/include",
                        "-x", "c", "-", "-o", binary], input=code, text=True, check=True)
        subprocess.run([binary], check=True)
print("FG-V74 UBO segment probe passed optimized and sanitized checks")
