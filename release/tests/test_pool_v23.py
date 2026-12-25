"""Exercise the production pool decision and descriptor calls without a device."""
from pathlib import Path
import subprocess, tempfile

vk = Path(__file__).resolve().parents[2] / "engine/gfx/vk_android"
draw = (vk / "vka_draw.c").read_text()
assert "g_pool_v23[0].pool = g_pool_v23[1].pool = VK_NULL_HANDLE" in draw
assert "g_cb = cb; vka_dyn_invalidate();" in draw
assert "g_pool_v23[1].pool = VK_NULL_HANDLE" in (vk / "vka_memu_draw.inc").read_text()
assert draw.count("g_pd[1].n = 0; g_pool_v23[1].pool = VK_NULL_HANDLE; g_dispatches++") == 2
assert "g_pool_v23[0].pool = VK_NULL_HANDLE" in draw[draw.index("if (istart) {"):]
decision = draw[draw.index("// FG-V23: replay thread"):draw.index("static void descriptor_begin_v23")]
push = draw[draw.index("static int sets_push("):draw.index("static void memu_bind_arena(void);")]
src = r"""
#include <stdint.h>
#include <assert.h>
#include <stdio.h>
typedef uintptr_t VkCommandBuffer, VkPipelineLayout, VkDescriptorSet;
typedef int VkPipelineBindPoint;
typedef struct { int push; VkPipelineLayout layout; int set0; } vka_layout;
#define VK_PIPELINE_BIND_POINT_COMPUTE 1
#define VK_NULL_HANDLE 0
#define VRED_ONCE(...) ((void)0)
#define cntvct() 0
static int g_prof, g_ps[3], g_dwn, g_dw;
static VkCommandBuffer g_cb=1;
static struct { int n; } g_pd[2];
static struct { uint32_t n; struct { VkDescriptorSet dstSet; } w[2]; } g_w;
static struct { int dev; } V;
static int push_same(int bp, VkPipelineLayout l) { (void)bp; (void)l; return 0; }
static VkDescriptorSet set_alloc(int set) { return set; }
static void set_no_nulls(void) {}
static unsigned binds, feedback, missing, second=2, bound_n;
static void vka_tex_pfb_draw(void) { feedback++; }
static VkDescriptorSet vka_bindless_set(void) { return missing ? 0 : 1; }
static VkDescriptorSet vka_pfb_set(void) { return second; }
static void noop(void) {}
static void bind(VkCommandBuffer cb,int bp,VkPipelineLayout l,int first,unsigned n,
                 const VkDescriptorSet *p,int count,void *d) {
    (void)cb;(void)bp;(void)l;(void)p;(void)count;(void)d;
    if(first) { binds++; bound_n=n; }
}
#define vkCmdPushDescriptorSetKHR(...) noop()
#define vkUpdateDescriptorSets(...) noop()
static struct { void (*noop)(void); void (*vkCmdBindDescriptorSets)(VkCommandBuffer,int,VkPipelineLayout,int,unsigned,const VkDescriptorSet*,int,void*); } vk={noop,bind};
""" + decision + push + r"""
int main(void) {
    (void)g_dwn; (void)g_dw; (void)V; (void)g_pd; (void)g_simple_v23; (void)g_simple_count_v23; (void)g_walk_count_v23;
    vka_layout a={1,10,1}, b={0,11,1};
    g_pool_memo_v23=1;
    assert(sets_push(&a,0,1) && sets_push(&a,0,1) && binds==1 && feedback==2 && bound_n==2);
    sets_push(&a,1,1); sets_push(&a,0,1); assert(binds==2 && feedback==4);
    sets_push(&b,0,1); sets_push(&b,0,1); assert(binds==3);
    second=0; sets_push(&b,0,1); assert(binds==4 && bound_n==1);
    second=3; sets_push(&b,0,1); assert(binds==5);
    g_cb++; sets_push(&b,0,1); assert(binds==6);
    missing=1; sets_push(&b,0,1); missing=0; sets_push(&b,0,1); assert(binds==7);
    sets_push(&b,0,0); sets_push(&b,0,1); assert(binds==8);
    g_pool_memo_v23=0; sets_push(&b,0,1); sets_push(&b,0,1);
    assert(binds==10 && g_pool_binds_v23==10 && g_pool_hits_v23==3 && feedback==14);
    puts("FG-V23 pool state and feedback checks passed");
}
"""
with tempfile.TemporaryDirectory() as td:
    exe = Path(td) / "pool"
    subprocess.run(["cc","-std=c11","-O2","-Wall","-Wextra","-Werror","-x","c","-","-o",str(exe)],
                   input=src, text=True, check=True)
    subprocess.run([str(exe)], check=True)
