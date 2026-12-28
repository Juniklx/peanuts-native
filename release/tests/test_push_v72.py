"""Check the production push descriptor cache against a full-state model, without a GPU."""
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[2]
src = (root / "engine/gfx/vk_android/vka_draw.c").read_text()
cache = src[src.index("static struct { uint64_t *w; size_t n, cap; } g_pd"):src.index("// The replay statistics")]
push = src[src.index("static VkWriteDescriptorSet g_dw["):src.index("static int g_sets_dry")]
fixture = r"""
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <vulkan/vulkan_core.h>
#define VKA_DESC_MAX 32
#define VKA_ENV(k,d) (d)
static int draw_delta_default(void) { return 0; }
static int g_draw_env_snapshot = 1, g_draw_push_delta, g_draw_push_dedup;
static struct { uint32_t n; VkWriteDescriptorSet w[VKA_DESC_MAX]; } g_w;
"""
model = r"""
typedef struct { unsigned layout, n, binding[32], value[32]; } State;
int main(void) {
    VkDescriptorBufferInfo buf[32] = {0};
    VkDescriptorImageInfo img[32] = {0};
    VkBufferView view[32] = {0};
    for (int mode = 0; mode < 4; ++mode) {
        g_draw_push_dedup = mode & 1;
        g_draw_push_delta = mode >> 1;
        State prev[2] = {0}, s = {.layout=1, .n=32};
        g_pd[0].n = g_pd[1].n = 0;
        srand(72);
        unsigned hits[3] = {0};
        for (int step = 0; step < 20000; ++step) {
            unsigned c = rand()%2;
            if (rand()%19 == 0) s.layout = 1 + rand()%4;
            if (rand()%23 == 0) s.n = 1 + rand()%32;
            if (rand()%7 == 0) s.binding[rand()%s.n] ^= 32;
            int edits = rand()%4;
            while (edits--) ++s.value[rand()%s.n];
            int invalid = rand()%71 == 0;
            int full = invalid || s.layout != prev[c].layout || s.n != prev[c].n;
            unsigned changed[32], count = 0;
            g_w.n = s.n;
            for (unsigned i=0; i<s.n; ++i) {
                if (s.binding[i] != prev[c].binding[i]) full = 1;
                if (s.value[i] != prev[c].value[i]) changed[count++] = i;
                VkWriteDescriptorSet *w = &g_w.w[i];
                *w = (VkWriteDescriptorSet){.dstBinding=i+s.binding[i], .descriptorCount=1};
                if (i%3 == 0) {
                    w->descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
                    buf[i].offset = s.value[i]; w->pBufferInfo = buf+i;
                } else if (i%3 == 1) {
                    w->descriptorType = VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE;
                    img[i].imageView = s.value[i]; w->pImageInfo = img+i;
                } else {
                    w->descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_TEXEL_BUFFER;
                    view[i] = s.value[i]; w->pTexelBufferView = view+i;
                }
            }
            if (invalid) g_w.w[s.n-1].descriptorCount = 2;
            int expected = full ? 0 : count ? (g_draw_push_delta ? 2 : 0) : g_draw_push_dedup;
            memset(g_dw, 0xff, sizeof g_dw);
            int actual = push_same(c ? VK_PIPELINE_BIND_POINT_COMPUTE : VK_PIPELINE_BIND_POINT_GRAPHICS, s.layout);
            assert(actual == expected);
            ++hits[actual];
            if (actual == 2) {
                assert(g_dwn == count);
                for (unsigned j=0; j<count; ++j)
                    assert(g_dw[j].dstBinding == g_w.w[changed[j]].dstBinding);
            }
            if (!g_draw_push_delta) assert(g_dw[0].dstBinding == UINT32_MAX);
            prev[c] = s;
            if (invalid) prev[c].n = 0;
        }
        assert(hits[0] && !!hits[1] == g_draw_push_dedup && !!hits[2] == g_draw_push_delta);
    }
    free(g_pd[0].w); free(g_pd[1].w);
}
"""
with tempfile.TemporaryDirectory() as tmp:
    binary = Path(tmp) / "push"
    subprocess.run(["cc", "-std=c11", "-O2", "-Wall", "-Wextra", "-Werror",
                    "-DVK_USE_64_BIT_PTR_DEFINES=0", "-I", root / "third_party/vulkan-headers/include",
                    "-x", "c", "-", "-o", binary], input=fixture + cache + push + model,
                   text=True, check=True)
    subprocess.run([binary], check=True)
print("Push descriptor model: 80000 decisions verified")
