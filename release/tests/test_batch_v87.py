"""Exercise the V87 production loop and trial schedule with mock placements."""
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[2]
vk = root / "engine/gfx/vk_android"
draw = (vk / "vka_draw.c").read_text()
code = r"""
#include <assert.h>
#include <vulkan/vulkan_core.h>
#include "vka_write82.h"
#include "vka_ubo83.h"
#include "vka_batch87.h"
#define VKA_DESC_MAX 8
#define VKA_R_BUF 1
static _Atomic uint64_t epoch=1, *epoch83=&epoch;
static _Atomic int g_nsbw;
static int block87=2, g_stage_hot_v105=1, mode82, mode83;
static unsigned writes87, g_ubs_place;
static ubo83_span slots83[2][64];
static struct { struct { int n; } q; } UB;
static struct { uint64_t ub_range, ub_align; } V={512,16};
static struct { VkWriteDescriptorSet w[8]; VkDescriptorBufferInfo bi[8]; unsigned ad[8],dim[8],n; } g_w;
static struct { int desc,what,elem,binding,addr,size,dim; } r[10];
int vka_ubo83_fill(ubo83_span *s, uint64_t addr, uint64_t gen) {
    if (gen!=1 || addr>=512) return 0;
    *s=(ubo83_span){gen,0,512,32,99};
    return 1;
}
static int run(int st,int n,unsigned diag) {
    g_w.n=0;
"""
start = draw.index("    int batch87 =")
code += draw[start:draw.index("        if (g_w.n == VKA_DESC_MAX)", start)]
code += r"""
        return i;
    }
    return n;
}
int main(void) {
    for(int i=0;i<10;i++) {
        r[i].desc=VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
        r[i].what=1; r[i].binding=i; r[i].addr=16*i; r[i].size=32; r[i].dim=2;
        g_w.w[i%8].pImageInfo=(void*)1;
    }
    assert(run(0,10,0)==8 && writes87==8 && g_ubs_place==8);
    for(unsigned i=0;i<8;i++) {
        assert(g_w.w[i].pBufferInfo==&g_w.bi[i] && !g_w.w[i].pImageInfo);
        assert(g_w.bi[i].offset==32+16*i && g_w.bi[i].range==32 && g_w.bi[i].buffer==99);
        assert(g_w.ad[i]==16*i && g_w.dim[i]==2 && g_w.w[i].dstBinding==i);
    }
    r[3].elem=1; assert(run(1,8,0)==3); r[3].elem=0;
    r[4].size=512; assert(run(1,8,0)==4); r[4].size=32;
    r[1].addr=17; assert(run(1,8,0)==1); r[1].addr=16;
    r[2].desc=VK_DESCRIPTOR_TYPE_STORAGE_BUFFER; assert(run(0,8,0)==2);
    assert(!run(2,8,0) && !run(1,8,1));
    UB.q.n=1; assert(!run(1,8,0)); UB.q.n=0;
    g_nsbw=1; assert(!run(1,8,0)); g_nsbw=0;
    block87=1; assert(!run(0,8,0)); block87=3;
    epoch=2; assert(!run(0,8,0));
    batch87_trial t={0}; int valid;
    for(int i=0;i<5;i++) batch87_step(&t,1,3000,&valid);
    assert(!batch87_step(&t,1,1920,&valid) && !valid && !t.ab.warm);
    for(int i=0;i<5;i++) batch87_step(&t,1,2800,&valid);
    for(int b=1;b<=4;b++) for(int j=0;j<8;j++) {
        assert(t.ab.block==b-1 && t.ab.tick==j);
        int next=batch87_step(&t,1,2500,&valid);
        assert(valid && next==(j<7 ? b : b==4 ? 0 : b+1));
    }
    t=(batch87_trial){0};
    for(int i=0;i<90;i++) assert(!batch87_step(&t,1,0,&valid));
    assert(t.ab.block==4 && !valid);
}
"""
with tempfile.TemporaryDirectory() as tmp:
    binary = Path(tmp) / "batch87"
    for flags in (["-O2"], ["-O1", "-no-pie", "-fsanitize=address,undefined",
                            "-fno-sanitize-recover=all"]):
        subprocess.run(["cc", "-std=c11", "-Wall", "-Wextra", "-Werror", *flags,
                        "-DVK_USE_64_BIT_PTR_DEFINES=0", "-I", root / "third_party/vulkan-headers/include",
                        "-I", vk, "-x", "c", "-", "-o", binary], input=code, text=True, check=True)
        subprocess.run([binary], check=True)
print("V87 UBO writes, fallback, CPU caps and ABBA passed")
