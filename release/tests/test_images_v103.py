"""Exercise the production image run with a changing resolver and mixed writes."""
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[2]
vk = root / "engine/gfx/vk_android"
draw = (vk / "vka_draw.c").read_text()
code = r"""
#include <assert.h>
#include <vulkan/vulkan_core.h>
#include "vka_bind.h"
#include "vka_write82.h"
typedef struct { uint64_t key; } vka_shader;
enum { VKA_DESC_MAX = 8 };
static int g_prof, g_class_nlog, calls;
static uint64_t g_ps[6], g_bs_frame, g_bs_fence;
static VkCommandBuffer g_cb;
static unsigned cntvct(void) { static unsigned tick; return ++tick; }
static int ui40_binding(uint64_t key, unsigned b) { return key == 4 && b == 5; }
static void class_note(const vka_shader *sh, int st, const vka_res *b, int tid, int storage) {
    assert(sh->key == 4 && st < 2 && b->tid == tid && !storage);
}
static int vka_tex_img_samp_rec(int tid,int sid,VkCommandBuffer cb,uint8_t dim,
    uint64_t frame,uint64_t fence,VkImageView *v,VkSampler *s) {
    ++calls;
    assert(cb == g_cb && frame == g_bs_frame && fence == frame+1);
    if (tid == 99) return 0;
    *v = 1000*frame+tid+dim;
    *s = 1000*fence+sid;
    return 1;
}
"""
code += draw[draw.index("typedef struct { VkWriteDescriptorSet w[VKA_DESC_MAX]"):draw.index("static writes_t g_w;")+len("static writes_t g_w;")]
code += draw[draw.index("static struct { unsigned long long runs, images"):draw.index("} stats103;")+len("} stats103;")]
code += draw[draw.index("static inline int image_run103"):draw.index("static unsigned g_ground37_layout;")]
code += r"""
int main(void) {
    vka_shader sh = {4};
    vka_res r[9];
    for (unsigned t=0; t<100000; ++t) {
        g_bs_frame=t+1; g_bs_fence=t+2; g_prof=t%2;
        unsigned start=t%3, stop=t%5;
        g_w.n=start;
        for (unsigned i=0;i<9;i++) {
            r[i]=(vka_res){.what=VKA_R_TEX,.desc=VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
                .binding=10+i,.dim=1,.tid=1+t%30,.sid=t%16};
            if (i<8 && t%11==0) {
                g_w.w[i]=(VkWriteDescriptorSet){.descriptorCount=1,.descriptorType=VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
                    .pBufferInfo=&g_w.bi[i],.dstSet=55};
                g_w.ad[i]=123;
            }
        }
        unsigned kind=(t/5)%8;
        switch (kind) {
        case 0: r[stop].tid=99; break;
        case 1: r[stop].binding=5; break;
        case 2: r[stop].elem=1; break;
        case 3: r[stop].what=VKA_R_IMG; break;
        case 4: r[stop].desc=VK_DESCRIPTOR_TYPE_STORAGE_IMAGE; break;
        case 5: r[stop].tid=0; break;
        case 6: stop=8-start; break;
        case 7: stop=3; break;
        }
        int miss=0; calls=0;
        int n=image_run103(1,&sh,r,kind==7?3:9,&miss);
        assert(n==(int)stop && miss==(kind==0) && calls==n+miss && g_w.n==start+stop);
        for (unsigned i=0;i<stop;i++) {
            unsigned k=start+i;
            VkWriteDescriptorSet *w=&g_w.w[k];
            assert(w->sType==VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET && !w->dstSet && !w->pNext);
            assert(!w->pBufferInfo && !w->pTexelBufferView && w->pImageInfo==&g_w.ii[k]);
            assert(w->descriptorCount==1 && w->descriptorType==r[i].desc && w->dstBinding==10+i && !w->dstArrayElement);
            assert(!g_w.ad[k] && g_w.dim[k]==1 && w->pImageInfo->imageLayout==VK_IMAGE_LAYOUT_GENERAL);
            assert(w->pImageInfo->imageView==1000*g_bs_frame+r[i].tid+1);
            assert(w->pImageInfo->sampler==1000*g_bs_fence+r[i].sid);
        }
    }
    assert(stats103.reused && stats103.reused<stats103.images && stats103.misses==12500);
}
"""
with tempfile.TemporaryDirectory() as tmp:
    binary = Path(tmp) / "images103"
    for flags in (["-O2"], ["-O1", "-no-pie", "-fsanitize=address,undefined",
                            "-fno-sanitize-recover=all"]):
        subprocess.run(["cc", "-std=c11", "-Wall", "-Wextra", "-Werror", *flags,
                        "-DVK_USE_64_BIT_PTR_DEFINES=0", "-I", root / "third_party/vulkan-headers/include",
                        "-I", vk, "-x", "c", "-", "-o", binary], input=code, text=True, check=True)
        subprocess.run([binary], check=True)
print("V103 mixed image runs passed")
