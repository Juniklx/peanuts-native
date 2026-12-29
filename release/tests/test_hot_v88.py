"""Run the Vulkan profiler with mocked timestamps and delayed completion."""
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[2]
vk = root / "engine/gfx/vk_android"
code = r"""
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <vulkan/vulkan_core.h>
static char lines[64][2048];
static int nlines, every=-1, fg, focus;
#define VLOG(...) do { assert(nlines<64); snprintf(lines[nlines++],2048,__VA_ARGS__); } while(0)
#define VRED VLOG
static int env(const char *k, int d) {
    if (!strcmp(k,"DM_VK_FOCUS_V89")) return focus;
    if (!strcmp(k,"DM_VK_HOT_V88")) return 1;
    if (!strcmp(k,"DM_VK_GPUPROF")) return every;
    if (!strcmp(k,"DM_LSFG")) return fg;
    return d;
}
#define VKA_ENV env
static struct { VkDevice dev; VkPhysicalDeviceProperties props; } V;
static struct { PFN_vkGetDeviceProcAddr vkGetDeviceProcAddr; } vk;
uint64_t vka_n_rp, draws, done;
static uint64_t vka_done(void) { return done; }
static void vka_draw_stats(uint64_t *d,uint64_t *a,uint64_t *b,uint64_t *c) {
    *d=draws; if(a) *a=0; if(b) *b=0; if(c) *c=0;
}
static void vka_exec_counts(uint64_t *a,uint64_t *b,uint64_t *c) { *a=*b=*c=0; }
static void vka_enc_sync(void) {}
static void vka_inst_report77(void) {}
int vka_ground81_phase(void) { return 0; }
int vka_ground81_probe(void) { return 0; }
"""
code += (vk / "vka_gprof.c").read_text().replace('#include "vka.h"', '')
code += r"""
static void reset(VkCommandBuffer c,VkQueryPool p,uint32_t a,uint32_t n) { assert(n==NQ); }
static void stamp(VkCommandBuffer c,VkPipelineStageFlagBits s,VkQueryPool p,uint32_t i) {}
static VkResult get(VkDevice d,VkQueryPool p,uint32_t a,uint32_t n,size_t size,void *out,
                    VkDeviceSize stride,VkQueryResultFlags flags) {
    assert(done>=11 && flags==VK_QUERY_RESULT_64_BIT);
    for(unsigned i=0;i<n;i++) ((uint64_t*)out)[i]=i*1000000ull;
    return VK_SUCCESS;
}
static int contains(const char *s) {
    for (int i=0;i<nlines;i++) if(strstr(lines[i],s)) return 1;
    return 0;
}
int main(void) {
    hot88_schedule s={0};
    for(unsigned f=1;f<3000;f++) {
        if(hot88_due(&s,f,4200ull*f)) {
            assert(f==241+150*s.attempts);
            s.last=f; s.attempts++;
        }
        assert(!hot88_due(&s,f,4200ull*f));
    }
    assert(s.attempts==12);
    hot88_table t={0};
    for(int i=1;i<=257;i++) hot88_add(&t,"shape",(hot88_keys){.pixel=i},2);
    assert(t.count==256 && t.overflow==2);
    VkCommandBuffer cb=(VkCommandBuffer)1;
    g_ok=1; g_tick_ns=1; g_get=get; g_reset=reset; g_write=stamp;
    for(int i=1;i<=240;i++) { draws+=4200; vka_gp_sub_begin(cb,i); assert(!vka_gp_active); }
    every=0; draws+=4200; vka_gp_sub_begin(cb,241); assert(!vka_gp_active);
    every=-1; fg=1; draws+=4200; vka_gp_sub_begin(cb,242); assert(!vka_gp_active);
    fg=0; draws+=4200; vka_gp_sub_begin(cb,243); assert(vka_gp_active && !g_split);
    for(int i=0;i<3;i++) {
        vka_gp_pass("2000x1125x1 c0:37"); vka_n_rp++;
        for(int j=0;j<6;j++) vka_gp_note('v',j,i==2 && j==5 ? 8 : 7,3);
        vka_gp_mark(cb,"test",1);
    }
    vka_gp_part(cb);
    vka_gp_pass("depth"); ++vka_n_rp; vka_gp_mark(cb,"test",2);
    vka_n_rp+=2; vka_gp_mark(cb,"test",3);
    vka_gp_commit(cb,11); vka_gp_sub_begin(cb,244);
    assert(!vka_gp_active && !contains("FG-V88 GPU:"));
    done=11; vka_gp_sub_begin(cb,245);
    assert(contains("pass_ms=5.0000 single_ms=2.0000 mixed_ms=1.0000 empty_ms=1.0000 unknown_ms=1.0000"));
    assert(contains("ms=2.0000 steps=2 draws=12 fs=0000000000000007 geom=-/"));
    assert(contains("ms=3.0000 steps=3 draws=18"));
    assert(!contains("fs=0000000000000008"));
    assert(!contains("FG-V89 focus:"));
    nlines=0; focus=1;
    for(int f=246;f<=393;f++) { draws+=4500; vka_gp_sub_begin(cb,f); }
    assert(vka_gp_active && focus89.detail && schedule88.attempts==2);
    vka_gp_pass("2000x1125x1 c0:122 d:124"); ++vka_n_rp; vka_focus89_pass(123,456);
    for(int i=0;i<10;i++) {
        vka_gp_note('v',1,2+i,3);
        assert(vka_focus89_draw('v',1,2+i,3));
        char *meta=vka_focus89_input(259,0,4,1,0);
        assert(meta && !meta[0]);
        if(!i) strcpy(meta,"111");
    }
    vka_gp_mark(cb,"test",4);
    assert(!vka_focus89_draw('v',1,2,3));
    uint64_t px=UINT64_C(0xecb4242efaf4042b);
    vka_gp_pass("800x450x1 c0:122"); ++vka_n_rp; vka_focus89_pass(44,0);
    assert(!vka_focus89_draw('v',1,px,3));
    vka_gp_mark(cb,"test",5);
    vka_gp_pass("2400x1350x1 c0:43"); ++vka_n_rp; vka_focus89_pass(456,0);
    assert(!vka_focus89_draw('v',1,4,3));
    vka_gp_note('v',1,px,3);
    assert(vka_focus89_draw('v',1,px,3));
    vka_gp_mark(cb,"test",6);
    vka_gp_commit(cb,12); vka_gp_sub_begin(cb,394);
    assert(!contains("FG-V89 focus:"));
    done=12; vka_gp_sub_begin(cb,395);
    assert(contains("sample=2 detail=1 draws=11 inputs=10 lost=0 clipped=0"));
    assert(contains("step=1 valid=1 ms=1.0000 total_draws=10"));
    assert(contains("index=10 target=1 color=123 depth=456"));
    assert(contains("index=11 target=3 color=456 depth=0"));
    assert(contains("storage=0 meta=111") && contains("storage=0 meta=-"));
    begin89(1,8); g_pass_new=1;
    strcpy(g_pass,"2400x1350x1 c0:64"); vka_focus89_pass(42,0);
    for(int i=0;i<33;i++) vka_focus89_draw('v',1,UINT64_C(0xbd7ffdd435c6c3bc),3);
    for(int i=0;i<193;i++) vka_focus89_input(0,0,1,0,0);
    assert(focus89.n==32 && focus89.lost==1 && focus89.ni==192 && focus89.missing==1);
    begin89(1,3); assert(!focus89.detail && !focus89.n && !focus89.ni);

}
"""
with tempfile.TemporaryDirectory() as tmp:
    binary = Path(tmp) / "hot88"
    for flags in (["-O2"], ["-O1", "-no-pie", "-fsanitize=address,undefined",
                            "-fno-sanitize-recover=all"]):
        subprocess.run(["cc", "-std=gnu11", "-Wall", "-Werror", *flags,
                        "-I", root / "third_party/vulkan-headers/include",
                        "-I", vk, "-x", "c", "-", "-o", binary], input=code, text=True, check=True)
        subprocess.run([binary], check=True)
print("V88/V89 GPU sampling and selective binding traces, fences, mixed keys, overrides and overflow passed")
