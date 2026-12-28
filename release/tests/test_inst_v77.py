"""Compare production V77 decisions with V76 and exercise the one-shot diagnostic window."""
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[2]
vk = root / "engine/gfx/vk_android"
draw = (vk / "vka_draw.c").read_text()
prof = (vk / "vka_gprof.c").read_text()
abi = (root / "engine/gfx/nvn/dmsh_abi_vk.h").read_text().splitlines()
code = r'''
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vulkan/vulkan_core.h>
static int mock_mode = -1;
#define VKA_ENV(k,d) mock_mode
static char logs[4][640];
#define VLOG(...) snprintf(logs[0], sizeof logs[0], __VA_ARGS__)
static struct { uint32_t zero, zb, nb, na; } VI;
static struct { uint32_t n; VkWriteDescriptorSet w[64]; VkDescriptorBufferInfo bi[64]; } g_w;
void vka_inst_report77(void);
'''
code += '\n'.join(line for line in abi if line.startswith(('#define DMSH_VK_STAGE_BINDINGS ', '#define DMSH_VK_STAGE_FS '))) + '\n'
code += draw[draw.index("enum { INST_LOC ="):draw.index("typedef struct {\n    int valid; VkPipeline p; VkBuffer ib;")]
code += "typedef struct { uint32_t nw; ikw w[64]; } isnap;\n"
code += prof[prof.index("enum { BASE77"):prof.index("// gpb_sub_begin")]
code += draw[draw.index("typedef struct { uint64_t vs, fs, gs; double draws"):draw.index("static uint64_t ss_now(")]
code += '''
#undef VLOG
#define VLOG(...) snprintf(logs[rank], sizeof logs[rank], __VA_ARGS__)
'''
code += draw[draw.index("enum reason77 {"):draw.index("// The instanced variant")]
code += r'''
// Frozen reference from V76.
static int reference(const isnap *s, uint32_t *wv, uint32_t *wp, int64_t *delta, int fixed) {
    if (g_w.n != s->nw) return 0;
    int nd = 0; uint32_t m[2] = {0, 0};
    for (uint32_t i = 0; i < g_w.n; i++) {
        const VkWriteDescriptorSet *w = &g_w.w[i]; const ikw *k = &s->w[i];
        if ((w->dstBinding | w->dstArrayElement << 16) != k->binding || w->descriptorType != k->type) return 0;
        uint64_t a, b, c;
        if (w->pBufferInfo) { a = (uint64_t)w->pBufferInfo->buffer; b = w->pBufferInfo->offset; c = w->pBufferInfo->range; }
        else if (w->pImageInfo) { a = (uint64_t)w->pImageInfo->sampler; b = (uint64_t)w->pImageInfo->imageView; c = w->pImageInfo->imageLayout; }
        else { a = w->pTexelBufferView ? (uint64_t)*w->pTexelBufferView : 0; b = c = 0; }
        if (a == k->a && b == k->b && c == k->c) continue;
        if (w->descriptorType != VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER || a != k->a || c != k->c || nd == 2) return 0;
        m[nd++] = i;
    }
    if (nd == 0 && fixed) { *delta = 0; return 2; }   // the run's base again
    if (nd != 2) return 0;
    uint32_t v = m[0], f = m[1];
    if (g_w.w[v].dstBinding >= DMSH_VK_STAGE_BINDINGS || g_w.w[f].dstBinding < DMSH_VK_STAGE_FS * DMSH_VK_STAGE_BINDINGS || g_w.w[f].dstBinding >= (DMSH_VK_STAGE_FS + 1) * DMSH_VK_STAGE_BINDINGS) return 0;
    int64_t dv = (int64_t)g_w.bi[v].offset - (int64_t)s->w[v].b, dp = (int64_t)g_w.bi[f].offset - (int64_t)s->w[f].b;
    if (dv != dp) return 0;
    if (fixed && (v != *wv || f != *wp)) return 0;
    *wv = v; *wp = f; *delta = dv; return 2;
}
static isnap s;
static void setup(void) {
    static unsigned bindings[] = {1, 2, 256, 257};
    s.nw = g_w.n = 4;
    for (unsigned i = 0; i < 4; ++i) {
        s.w[i] = (ikw){bindings[i], VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 8, 128, 64};
        g_w.bi[i] = (VkDescriptorBufferInfo){8, 128, 64};
        g_w.w[i] = (VkWriteDescriptorSet){.dstBinding=bindings[i], .descriptorType=VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, .pBufferInfo=&g_w.bi[i]};
    }
    memset(&VI, 0, sizeof VI);
}
static enum reason77 check(void) {
    uint32_t a = 0, b = 2;
    int64_t d = 0;
    return inst_start77(&s, &a, &b, &d, 0);
}
int main(void) {
    setup(); assert(check() == I77_NONE);
    --g_w.n; assert(check() == I77_COUNT);
    setup(); ++g_w.w[0].dstBinding; assert(check() == I77_META);
    setup(); ++g_w.bi[0].buffer; assert(check() == I77_BUFFER);
    setup(); ++g_w.bi[0].range; assert(check() == I77_RANGE);
    setup(); ++g_w.bi[2].offset; assert(check() == I77_FS);
    s.w[2].binding = g_w.w[2].dstBinding = 128; assert(check() == I77_SINGLE);
    setup(); ++g_w.bi[0].offset; assert(check() == I77_VS);
    ++g_w.bi[1].offset; assert(check() == I77_STAGE);
    ++g_w.bi[2].offset; assert(check() == I77_MANY);
    --g_w.bi[1].offset; assert(check() == I77_OK);
    VI.nb = 33; assert(check() == I77_VERTEX);
    ++g_w.bi[2].offset; assert(check() == I77_DELTA);
    setup();
    VkDescriptorImageInfo img = {1, 2, VK_IMAGE_LAYOUT_GENERAL};
    g_w.w[0].pBufferInfo = NULL; g_w.w[0].pImageInfo = &img;
    s.w[0].type = g_w.w[0].descriptorType = VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE;
    assert(check() == I77_IMAGE);
    g_w.w[0].pImageInfo = NULL;
    s.w[0].type = g_w.w[0].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_TEXEL_BUFFER;
    assert(check() == I77_OTHER);
    for (unsigned i = 0; i < 50000; ++i) {
        setup();
        for (unsigned j = 0; j < 4; ++j) {
            if (rand()%2) g_w.bi[j].offset = 64 + 64*(rand()%3);
            if (!(rand()%32)) ++g_w.bi[j].buffer;
            if (!(rand()%32)) ++g_w.bi[j].range;
            if (!(rand()%32)) ++g_w.w[j].dstArrayElement;
        }
        VI.zero = rand()%2; VI.zb = rand()%32; VI.nb = rand()%34; VI.na = rand()%33;
        for (int fixed = 0; fixed <= 1; ++fixed) {
            uint32_t a = rand()%2, b = 2+rand()%2, x = a, y = b;
            int64_t d = 1, e = 1;
            int ok = reference(&s,&a,&b,&d,fixed) == 2;
            if (!fixed) ok = ok && !(VI.zero && VI.zb == INST_BIND) && VI.nb < 33 && VI.na < 32;
            enum reason77 r = fixed ? inst_cmp(&s,&x,&y,&e,1,0) : inst_start77(&s,&x,&y,&e,0);
            assert(ok == (r == I77_OK) && a == x && b == y && d == e);
        }
    }
    for (int i = 0; i < 40; ++i) record77(1,2,I77_OK);
    for (int i = 0; i < 20; ++i) record77(1,3,I77_DELTA);
    for (int i = 0; i < 512; ++i) record77(2,i,I77_IMAGE);
    assert(missed77 >= 258 && total77.total == 572 && total77.counts[I77_IMAGE] == 512);
    vka_inst_report77();
    assert(!total77.total && !missed77 && strstr(logs[0],"same=572 ok=40"));
    assert(strstr(logs[1],"same=40 ok=40") && strstr(logs[2],"same=20 ok=0"));
    diag77_begin(1,1);
    for (int i = 0; i < 2000; ++i) vka_diag77_submission(2999);
    assert(!diag77.heavy);
    for (unsigned i = 1; i <= BASE77; ++i) {
        diag77_begin(i,1); vka_diag77_submission(3000); diag77_begin(i,1);
        ss_begin77(); assert(!ss_enabled77 && diag77_interval(-1) == -1);
    }
    for (unsigned i = 1; i <= DURATION77; ++i) {
        diag77_begin(BASE77+i,1); ss_begin77();
        assert(ss_enabled77 && diag77_interval(-1) == 120);
        mock_mode = 0; ss_begin77(); assert(!ss_enabled77 && !diag77_interval(0));
        mock_mode = -1; assert(diag77_interval(30) == 30);
    }
    diag77_begin(BASE77+DURATION77+1,1);
    diag77_begin(1,1); diag77_begin(9999,1);
    assert(diag77.done && !vka_diag77_active && diag77_interval(-1) == -1);
    mock_mode = 1; ss_begin77(); assert(ss_enabled77);
    diag77_begin(10000,0); assert(!diag77.enabled && !diag77.heavy);
    return 0;
}
'''
with tempfile.TemporaryDirectory() as tmp:
    binary = Path(tmp) / "inst"
    for flags in (["-O2"], ["-O1", "-fsanitize=address,undefined", "-fno-sanitize-recover=all", "-no-pie"]):
        subprocess.run(["cc", "-std=c11", *flags, "-Wall", "-Wextra", "-Werror",
                        "-DVK_USE_64_BIT_PTR_DEFINES=0", "-I", root / "third_party/vulkan-headers/include",
                        "-x", "c", "-", "-o", binary], input=code, text=True, check=True)
        subprocess.run([binary], check=True)
print("V77: 100000 pair decisions, rejection reasons, overflow, window and overrides verified (optimized and sanitized)")
