"""Exercise V78 descriptor and fast joins with production code and mocked Vulkan calls."""
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[2]
vk = root / "engine/gfx/vk_android"
src = (vk / "vka_draw.c").read_text()


def section(a, b):
    start = src.index(a)
    return src[start:src.index(b, start)]


code = r'''
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <vulkan/vulkan_core.h>
#include "vka_bind.h"
#include "vka_retry84.h"
#include <stdatomic.h>
#include <pthread.h>
typedef int p_set_rt, p_scissor, vka_gmem_gen_t;
typedef struct { vka_bstate b; struct { uint64_t address, size; } vbuf[16]; uint32_t bind_gen, ubo_dirty[VKA_NSTAGE]; } vka_dstate;
typedef struct { int ind, mdi_cnt, count, base_vertex, itype, prim, instances, base_instance; uint64_t ibuf; } p_draw_idx;
typedef struct { uint64_t key; dmsh_vk_entry *e; dmsh_vk_bind *b; } vka_shader;
typedef struct { uint32_t *ptr; } vka_span;
static int gen, mode = 1, g_vs78, g_inst_stats76 = 1, g_dry_pool, g_skipped, vka_diag77_active;
static unsigned g_draws, mark, fail_variant, fail_pipeline, span = 1024;
static uint32_t table[256], args[5];
static struct { struct { int n; } q; } UB;
static struct { uint32_t n; VkWriteDescriptorSet w[64]; VkDescriptorBufferInfo bi[64]; uint64_t ad[64]; } g_w;
static struct { int zero; uint32_t zb, nb, na, used; VkVertexInputBindingDescription2EXT b[33]; VkVertexInputAttributeDescription2EXT a[32]; } VI;
static struct { VkPhysicalDeviceProperties props; unsigned ub_range; } V;
static struct { VkPipeline pipe; } DY;
static struct { int valid; } VB;
static struct { int n; } g_pd[1];
static struct { VkDescriptorPool pool; } g_pool_v23[1];
static vka_shader variant, *pixel;
static vka_shader *inst_variant(vka_shader *s, unsigned binding) {
    assert(s->key == 11 && binding == 2);
    return fail_variant ? NULL : &variant;
}
static unsigned pipeline(vka_shader **s) {
    assert(s[0] == &variant && s[1] == pixel);
    return fail_pipeline ? 0 : 10;
}
static uint64_t vka_addr_run(uint64_t addr, unsigned n, VkBuffer *b, VkDeviceSize *o) {
    assert(addr == 4096 && n == 65536); *b = 7; *o = 128; return span;
}
static int scratch(unsigned n, vka_span *out) { out->ptr = n == 20 ? args : table; return 1; }
#define vka_scratch(n,a,o) scratch(n,o)
#define vka_gfx_pipeline(s,l,k) pipeline(s)
#define vkCmdBindPipeline(...) dummy()
#define vkCmdPushDescriptorSetKHR(...) dummy()
static void noop(void) {}
static struct { void (*dummy)(void); } vk = {noop};
#define sets_push(...) 1
#define vka_gmem_gen() gen
#define vka_gmem_gen_eq(a,b) ((a)==(b))
#define vka_enc_total() mark
#define VKA_ENV(k,d) mode
#define VLOG(...) do { if (0) printf(__VA_ARGS__); } while (0)
'''
perf = (vk / "vka_perf.c").read_text()
code += perf[perf.index("static _Atomic int phase84;"):perf.index("static _Atomic int phase83;")]
code += section("enum { INST_LOC =", "// The instanced variant of shader")
code += section("static int vs78_slot(", "// The index buffer of a direct indexed draw")
code += r'''
static vka_dstate state;
static p_draw_idx draw;
static dmsh_vk_entry ve = {.bind_count=1}, fe = {.bind_count=1};
static dmsh_vk_bind bindings[2] = {{.binding=2,.kind=DMSH_VK_KIND_CBUF,.desc=VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,.reg=3,.count=1}}, frag;
static vka_shader vs = {11,&ve,bindings}, fs = {12,&fe,&frag};
static int start(void) {
    vka_dstate *d = &state;
    p_draw_idx *di = &draw;
    vka_shader *sh[VKA_NSTAGE] = {&vs,&fs};
    int i_ib=1, i_io=0, i_it=0; VkPipeline p=1;
    DY.pipe = 1; pixel = &fs; (void)g_inst_falls; (void)g_inst_runs;
'''
code += section("    int istart = 0; uint32_t i_wv", "    if (V.fb_loop) vka_tex_fb_loop_take();") + "{\n"
code += section("            int same76 =", "    } else if (!bind_sets(d, sh, lay, VK_PIPELINE_BIND_POINT_GRAPHICS, NULL))")
code += r'''
    return istart;
}
static int join(void) {
    uint32_t i_wv, i_wp;
    int ijoin; int64_t i_d = 0;
'''
code += section("            i_wv = RUN.wv;", "            if (!ijoin)")
code += r'''
    return ijoin;
}
static int fast(void) { return inst_fast(&state,NULL,0,NULL,0,&draw); }
static void prepare(void) {
    V.props.limits.maxVertexOutputComponents = 128; V.ub_range=4096;
    g_w.n = 3;
    for (unsigned i=0; i<3; ++i) {
        g_w.bi[i]=(VkDescriptorBufferInfo){7,64,64};
        g_w.w[i]=(VkWriteDescriptorSet){.dstBinding=i==0 ? 256 : i+1, .descriptorType=VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,.pBufferInfo=&g_w.bi[i]};
    }
    assert(inst_snap(&g_ia,1,1,0,0,&draw,&state)); g_ia.mark = mark;
    g_w.bi[1].offset=128; g_w.ad[1]=4096;
    state.b.ubo[0][0]=state.b.ubo[0][3]=(vka_range){4096,64};
}
int main(void) {
    int can;
    ve.bind_count=2;
    bindings[1]=(dmsh_vk_bind){.kind=DMSH_VK_KIND_TEX_UBO,.binding=3,.reg=3};
    assert(vs78_slot(&vs,&fs,2,&can)==3 && !can);
    bindings[1].reg=1; assert(vs78_slot(&vs,&fs,2,&can)==3 && can);
    frag.flags=DMSH_VK_BF_RW; assert(vs78_slot(&vs,&fs,2,&can)<0); frag.flags=0;
    bindings[0].count=2; assert(vs78_slot(&vs,&fs,2,&can)<0); bindings[0].count=1;
    mode=0; vs78_begin(); prepare(); assert(!start());
    mode=1; vs78_begin(); fail_variant=1; assert(!start() && stats78.no_variant==1);
    mode=0; vs78_begin(); mode=1; vs78_begin(); fail_variant=0;
    fail_pipeline=1; assert(!start()); fail_pipeline=0;
    span=32; assert(!start()); span=1024;
    VI.nb=33; assert(!start()); VI.nb=0;
    V.props.limits.maxVertexOutputComponents=64; assert(!start()); V.props.limits.maxVertexOutputComponents=128;
    assert(start() && RUN.solo && RUN.wv==1 && RUN.table[0]==0 && !RUN.win_p);
    assert(g_w.bi[0].range==64 && g_w.bi[1].range==1024 && g_w.bi[2].range==64);
    g_w.bi[1].range=64;
    for (unsigned i=0;i<50000;++i) {
        unsigned offset=rand()%1280;
        if (i%2) offset &= ~15u;
        g_w.bi[1].offset=offset;
        g_w.bi[0].offset=64+(rand()%7==0);
        g_w.bi[2].offset=64+(rand()%9==0);
        int ok=offset>=128 && !(offset&15) && offset+64<=1152 && g_w.bi[0].offset==64 && g_w.bi[2].offset==64;
        assert(join()==ok);
    }
    g_w.bi[0].offset=64; g_w.bi[1].offset=128; g_w.bi[2].offset=64;
    assert(join()); g_w.bi[0].offset=80; g_w.bi[1].offset=144; assert(!join());
    g_w.bi[0].offset=64; g_w.bi[1].buffer=12; assert(!join()); g_w.bi[1].buffer=7;
    RUN.n=INST_CAP; assert(!join()); RUN.n=1;
    inst_fast_arm(&state,NULL,0,NULL,0,&draw,1);
    assert(RUN.fast && RUN.iv==3 && RUN.ip==-1);
    state.ubo_dirty[1]=1; assert(!fast()); state.ubo_dirty[1]=0;
    state.ubo_dirty[0]=1; assert(!fast()); state.ubo_dirty[0]=8;
    state.b.ubo[0][3].addr=4113; assert(!fast());
    state.b.ubo[0][3].addr=5088; assert(!fast());
    state.b.ubo[0][3].addr=5056;
    UB.q.n=1; assert(!fast()); UB.q.n=0;
    ++gen; assert(!fast()); --gen;
    ++mark; assert(!fast()); --mark;
    ++state.bind_gen; assert(!fast()); --state.bind_gen;
    assert(fast() && RUN.table[1]==60 && RUN.args[1]==2 && stats78.fast==1);
    RUN.solo->starts=32; RUN.solo->joined=15;
    assert(!vs78_lookup(&vs,&fs,2) && stats78.throttled==1);
    RUN.solo->joined=16; assert(vs78_lookup(&vs,&fs,2));
    // A later paired run must compare both slots again.
    RUN.solo=NULL; RUN.wv=1; RUN.wp=0; RUN.win_p=1024;
    g_w.ad[0]=8192; state.b.ubo[1][2]=(vka_range){8192,64};
    state.b.ubo[0][0].addr=0; state.b.ubo[0][3].addr=4096;
    inst_fast_arm(&state,NULL,0,NULL,0,&draw,1);
    assert(RUN.fast && RUN.iv==3 && RUN.ip==2);
    state.b.ubo[0][3].addr+=16;
    assert(!fast());
    state.b.ubo[1][2].addr+=16;
    assert(fast() && RUN.table[2]==1 && stats78.fast==1);
    for (int i=0;i<300;i++) vs78_begin();
    assert(stats78.submissions==1 && !stats78.started && !stats78.fast && !stats78.throttled);
    ground81_state schedule={0};
    for (int i=0;i<5;i++) retry84_step(&schedule,1);
    assert(retry84_step(&schedule,0)==0);
    for (int i=0;i<4;i++) assert(!retry84_step(&schedule,1));
    for (int b=1;b<=4;b++) {
        for (int i=0;i<8;i++) assert(retry84_step(&schedule,1)==b);
        phase84=b; vs78_begin();
        vs78_pair *r=vs78_lookup(&vs,&fs,2);
        assert(r && !r->starts && !r->joined);
        r->starts=32; r->joined=15;
        int trial=b==2 || b==3;
        for (int j=1;j<=64;j++) {
            vs78_pair *q=vs78_lookup(&vs,&fs,2);
            assert(!!q==(trial && j%16==0));
            if (q) { assert(q->retry84); start84(q); }
        }
        assert(counts84.retries==(trial?4u:0u));
        if (trial) { join84(r); assert(counts84.retry_joins==1); }
        r->joined=r->starts;
        assert(vs78_lookup(&vs,&fs,2)==r && !r->retry84);
        start84(r); join84(r);
        vs78_begin();
        assert(totals84[b-1].limited==64 && totals84[b-1].retry_starts==(trial?4u:0u));
        assert(totals84[b-1].joins==(trial?2u:1u));
    }
    phase84=retry84_step(&schedule,1); vs78_begin();
    assert(!block84 && schedule.block==4 && !retry84_step(&schedule,1));
    puts("V84: ABBA, interruptions, retry budget, pair reset and counters passed");
    return 0;
}
'''
with tempfile.TemporaryDirectory() as tmp:
    binary = Path(tmp) / "inst78"
    for flags in (["-O2"], ["-O1", "-fsanitize=address,undefined", "-fno-sanitize-recover=all", "-no-pie"]):
        subprocess.run(["cc", "-std=c11", *flags, "-Wall", "-Wextra", "-Werror",
                        "-DVK_USE_64_BIT_PTR_DEFINES=0", "-I", root / "third_party/vulkan-headers/include",
                        "-I", vk, "-x", "c", "-", "-o", binary], input=code, text=True, check=True)
        subprocess.run([binary], check=True)
print("V78: 50000 joins, unchanged fragment bindings, fast path, limits and fallbacks passed both builds")
