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
#include "vka_ubo83.h"
#include "vka_ground81.h"
#include "vka_diag98.h"
static counters98 stats98;
static int diag98=1,g_prof=1;
static uint64_t cntvct(void) { static uint64_t tick; return ++tick; }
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
perf = (vk / "vka_perf.c").read_text()
code += perf[perf.index("static _Atomic int phase83;"):perf.index("// Only publish counters")]
code += r"""
static ubo83_span slots83[2][64];
static const _Atomic uint64_t *epoch83;
static int mode83, overlap, shortcut96, selected96;
static unsigned total83, hits83, fills83, g_ubs_place;
static struct { struct { int n; } q; } UB;
static struct { unsigned ub_range, ub_align; } V={65536,256};
static int ub_overlaps(uint64_t a,uint64_t n) { return overlap && a<=0x3200 && a+n>0x3200; }
static int fast(int st,uint64_t addr,uint64_t size,unsigned binding,unsigned elem,VkDescriptorBufferInfo *bi) {
    struct { uint64_t addr,size; unsigned binding,elem; } r[]={{addr,size,binding,elem}};
    struct { struct { struct { uint64_t addr,size; } ubo[1][1]; } b; } state={0}, *d=&state;
    d->b.ubo[0][0].addr=addr;
    d->b.ubo[0][0].size=size;
    unsigned i=0;
"""
code += draw[draw.index("            int direct83 = 0;"):draw.index("            if (!direct83) {",draw.index("            int direct83 = 0;"))]
code += "    selected96=shadow_hit96; return direct83;\n}\n"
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
    epoch83=vka_ubo83_epoch();
    VkDescriptorBufferInfo bi;
    assert(epoch83 && fast(0,0x3100,256,0,0,&bi)==2 && !total83 && !fills83);
    assert(fast(0,0x3200,256,0,0,&bi)==1 && !hits83);
    slots83[0][0]=(ubo83_span){0}; g_ubs_place=0;
    epoch83=NULL; assert(!fast(0,0x3100,256,0,0,&bi));
    epoch83=vka_ubo83_epoch();
    mode83=2;
    assert(fast(0,0x3100,256,0,0,&bi)==2);
    assert(fast(0,0x3200,256,0,0,&bi)==1);
    assert(bi.buffer==17 && bi.offset==0x2200 && bi.range==256);
    UB.q.n=overlap=1;
    assert(!fast(0,0x3200,256,0,0,&bi));
    assert(fast(0,0x3100,256,0,0,&bi)==1);
    assert(!selected96);
    shortcut96=1;
    assert(!fast(0,0x3200,256,0,0,&bi) && !selected96);
    mode83=0;
    assert(!fast(0,0x3200,256,0,0,&bi) && selected96);
    assert(!fast(0,0x3200,65536,0,0,&bi) && !selected96);
    assert(!fast(0,0x3201,256,0,0,&bi) && !selected96);
    shortcut96=0; mode83=2;
    UB.q.n=0;
    assert(!fast(5,0x3100,256,0,0,&bi) && !fast(0,0x3100,256,0,1,&bi));
    assert(!fast(0,0x3100,0,0,0,&bi) && !fast(0,0x3100,UINT64_MAX,0,0,&bi));
    assert(!fast(0,0x6f00,257,0,0,&bi) && !fast(0,0x8000,64,0,0,&bi));
    for (unsigned a=0;a<65536;a++) {
        int ok=fast(1,a,256,3,0,&bi);
        assert(!!ok==(a>=placed.lo && a+256<=placed.hi && !(a%256)));
        if (ok) assert(bi.buffer==17 && bi.offset==a-0x1000 && bi.range==256);
    }
    assert(hits83+fills83==g_ubs_place && g_ubs_place<total83);
    ground81_state trial={0};
    int last=0;
    for(int j=0;j<37;j++) {
        int next=ground81_step(&trial,1);
        phase83=trial.block==4 ? 0 : next;
        last=vka_ubo83_begin(last,20,last==2?14:0,last==2?3:0);
    }
    assert(!last && calls83[0]==320 && calls83[1]==320 && reused83==224 && filled83==48);
    check(placed.lo, 0, 0);
    check(placed.lo, 4, 1);
    check(placed.hi-1, UINT64_MAX, 1);
    check(placed.hi, 64, 0);
    check(0x8000, 64, 0);
    for (uint64_t a=0; a<0x10000; ++a)
        check(a, (a % 8192)+1, a>=placed.lo && a<placed.hi);
    g_rlc_tp = NULL;
    epoch83=vka_ubo83_epoch();
    assert(!epoch83 && !fast(0,0x3100,256,0,0,&bi));
    check(placed.lo, 32, 0);
    g_rlc_tp = __builtin_thread_pointer();
    epoch83=vka_ubo83_epoch();
    ++g_sg_gen;
    assert(!fast(0,0x3100,256,0,0,&bi));
    placed.buf = 27;
    check(placed.lo, 32, 0);
    g_rlc.gen = g_sg_gen;
    g_rlc.s[slot] = (seg_t){.lo=0x1000, .hi=0x3000, .buf=33};
    check(placed.lo, 32, 0);
    g_rlc.s[slot] = placed;
    check(placed.lo, 32, 1);
    assert(fast(0,0x3100,256,64,0,&bi)==2 && bi.buffer==27);
}
"""
with tempfile.TemporaryDirectory() as tmp:
    binary = Path(tmp) / "ubo"
    for flags in (["-O2"], ["-O1", "-no-pie", "-fsanitize=address,undefined",
                            "-fno-sanitize-recover=all"]):
        subprocess.run(["cc", "-std=c11", "-Wall", "-Wextra", "-Werror", *flags,
                        "-DVK_USE_64_BIT_PTR_DEFINES=0", "-I", root / "third_party/vulkan-headers/include",
                        "-I", vk, "-x", "c", "-", "-o", binary], input=code, text=True, check=True)
        subprocess.run([binary], check=True)
print("FG-V74/V83 UBO probe, generations, guards and ABBA counters passed optimized and sanitized checks")
