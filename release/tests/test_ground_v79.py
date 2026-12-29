"""Exercise the actual terrain snapshot and command buffer split logic together."""
from pathlib import Path
import subprocess
import tempfile

vk = Path(__file__).resolve().parents[2] / "engine/gfx/vk_android"
draw = (vk / "vka_draw.c").read_text()
exe = (vk / "vka_exec.c").read_text()


def section(src, begin, end):
    start = src.index(begin)
    return src[start:src.index(end, start)]


code = r'''
#include <assert.h>
#include "vka_ground81.h"
static int phase81, allow81, calls81, count81[2];
int vka_ground81_phase(void) { return phase81; }
void vka_ground81_count(int scoped) { ++count81[scoped]; }
static int vka_bar_scoped(void) { return allow81; }
enum { VK_PIPELINE_STAGE_TRANSFER_BIT=1, VK_ACCESS_TRANSFER_WRITE_BIT=2,
       VK_PIPELINE_STAGE_ALL_COMMANDS_BIT=4, VK_ACCESS_MEMORY_READ_BIT=8, VK_ACCESS_MEMORY_WRITE_BIT=16 };
#include <stdint.h>
#include <stdio.h>
#include <stdatomic.h>
#include <string.h>
typedef int VkCommandBuffer, VkImageView, VkFormat;
typedef struct { uint64_t serial; } prog_t;
typedef struct { uint64_t key; } vka_shader;
typedef struct { vka_shader *sh[2]; unsigned bad; } vka_progsh;
typedef struct { prog_t *bst[2]; int rast_discard; } vka_dstate;
typedef struct { unsigned binding; int elem,tid,dim,what,desc; } vka_res;
enum { VKA_BAD_MISSING=256, VKA_R_TEX=1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER=1, VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE=2 };
static struct { vka_res r[2][3]; int n[2]; } g_wk;
static struct { int on,rt,has_rt; } R;
static struct { vka_dstate d; int rt,has_rt; } S;
static int g_pass80;
static int g_cb, g_nx, g_chunk_draws=125, g_target76=150, pass=125, mode, prof, mask=7, fail;
static unsigned copies, barriers, width=2000;
static uint64_t frame, vka_n_rp, g_stat_draws, g_chunk_d0;
static prog_t prog={5};
static vka_shader fs;
static int option(const char *k) {
    if (!strcmp(k,"DM_VK_GROUND_BATCH_V79")) return mode;
    if (!strcmp(k,"DM_VK_BOTW_GROUND_V37")) return mask;
    if (!strcmp(k,"DM_VK_CHUNK_PASS")) return pass;
    return 0;
}
#define VKA_ENV(k,d) option(k)
#define VLOG(...) do { if (0) printf(__VA_ARGS__); } while (0)
#define vka_gp_split() prof
#define vka_tail90_hold(extra) 0
#define vka_rp_open_for(a,b) (R.on && R.rt==*(a) && (b))
#define vka_rp_split_ok(a,b) (!vka_rp_open_for(a,b))
static uint64_t vka_frame(void) { return frame; }
static int rt_same(const int *a,int b,const int *c,int e) { return b && e && *a==*c; }
static int vka_rp_depth(uint32_t *w,uint32_t *h) { *w=width; *h=width; return 1; }
static void vka_rp_end(void) { R.on=0; }
static void chunk(void) { ++g_nx; ++g_cb; g_chunk_d0=g_stat_draws; }
static void vka_barrier(int cb) { assert(cb==g_cb && !R.on); ++barriers; }
static void vka_barrier_stages(int cb,int src,int sa,int dst,int da) {
    assert(cb==g_cb && !R.on && src==1 && sa==2 && dst==4 && da==24);
    ++calls81;
}
static int vka_shrine36_copy(int id,unsigned slot,int cb,int *fmt) {
    assert(id>0 && slot>=3 && slot<=5 && cb==g_cb && !R.on);
    *fmt=1; ++copies; return !fail;
}
'''
code += section(draw, 'typedef struct {\n    unsigned mask;\n    int id[3];', 'uint64_t vka_crash63_source(')
code += section(draw, 'static unsigned g_ground37_layout;', 'static int stage_writes(')
code += section(draw, 'static struct { uint64_t serial; vka_progsh ps; } g_pm', 'int prog_ps(')
code += next(line for line in exe.splitlines() if line.startswith('enum { NCHUNK =')) + '\n'
code += section(exe,'static inline void chunk_check(void)', 'static uint64_t g_cur_fence;   // the fence of the submission')
code += r'''
static void terrain(int layout,int id) {
    static const unsigned binding[2][3]={{263,261,262},{264,263,262}};
    vka_shader *sh[]={NULL,&fs};
    vka_dstate *d=&S.d;
    int mesh=0, has_rt=S.has_rt, *rt=&S.rt;
    fs.key=layout==1 ? 0x7636e1d2542c221aULL : 0xeadbb36f187df11eULL;
    g_wk.n[1]=3;
    for (int i=0;i<3;++i) g_wk.r[1][i]=(vka_res){binding[layout-1][i],0,id+i,1,1,1};
    chunk_check();
'''
code += section(draw,'    g_ground37_layout = !mesh','    if (!mesh && sh[1] && !d->rast_discard && sh[1]->key == 0x0bdc6f4d45124c83ULL)')
code += r'''
    if (!R.on) { ++vka_n_rp; R.on=1; R.rt=S.rt; R.has_rt=has_rt; }
    ++g_stat_draws;
}
static void reset(int on,int before) {
    ++frame; mode=on; copies=barriers=0; g_stat_draws=before; g_chunk_d0=0;
    g_cb=1; g_nx=1; R.on=0; S.rt=S.has_rt=1; S.d.bst[1]=&prog;
    g_pm[5].serial=5; g_pm[5].ps.sh[1]=&fs;
    ground79_begin();
}
int main(void) {
    // Two terrain programs, 70 draws, the part would have ended after 61.
    for (int on=0;on<2;++on) {
        reset(on,89);
        for (int i=0;i<70;++i) terrain(i<43?1:2,10);
        assert(copies==(on?3:6) && barriers==(on?2:4));
        if (on) assert(terrain79.holds==1 && terrain79.deferred==9 && terrain79.reused==69);
        fs.key=1; chunk_check(); assert(g_nx==2);
    }
    reset(1,149); terrain(1,10); terrain(2,20);
    assert(copies==6 && barriers==4 && g_shrine36.id[0]==20);
    reset(1,149); terrain(1,10); vka_rp_end(); terrain(1,10); assert(copies==6 && g_nx==2);
    reset(1,149); terrain(1,10); ++frame; terrain(1,10); assert(copies==6 && g_nx==2);
    reset(1,149); terrain(1,10); ++g_cb; terrain(1,10); assert(copies==6 && g_nx==2);
    reset(1,149); terrain(1,10); ++S.rt; terrain(1,10); assert(copies==6 && g_nx==2);
    reset(1,149); terrain(1,10); g_pm[5].serial=69; terrain(1,10); assert(g_nx==2 && terrain79.misses);
    reset(1,149); terrain(1,10); g_pm[5].ps.bad=2; chunk_check(); assert(g_nx==2); g_pm[5].ps.bad=0;
    reset(1,149); terrain(1,10); S.d.rast_discard=1; chunk_check(); assert(g_nx==2); S.d.rast_discard=0;
    reset(1,149); fail=1; terrain(1,10); fail=0; terrain(1,10); assert(g_nx==2 && copies==6);
    reset(1,149); mask=0; terrain(1,10); terrain(1,10); assert(!copies && g_nx==2); mask=7;
    reset(1,124); g_nx=0; terrain(1,10); terrain(1,10); assert(g_nx==1 && copies==6);
    reset(1,149); terrain(1,10); prof=250; chunk_check(); assert(g_nx==2); prof=0;
    reset(1,149); terrain(1,10); pass=149; chunk_check(); assert(g_nx==2); pass=125;
    reset(1,149); terrain(1,10); width=4096; chunk_check(); assert(g_nx==1); width=2000;
    reset(1,149); terrain(1,10); g_nx=NCHUNK; chunk_check(); assert(g_nx==NCHUNK && R.on);
    reset(1,149); terrain(1,10);
    for (unsigned n=1;n<=4096;++n) {
        unsigned cap=n/2<96?n/2:96;
        assert(!vka_ground_hold79(&S.d,cap,n));
        if (cap) assert(vka_ground_hold79(&S.d,cap-1,n));
    }
    for (int i=0;i<75;++i) terrain(1,10);
    assert(g_nx==1 && copies==3);
    terrain(1,10); assert(g_nx==2 && copies==6);
    for (int i=0;i<305;++i) { reset(1,120); terrain(1,10); assert(copies==3); }
    reset(0,0); assert(!terrain79.submissions && !terrain79.deferred);
    ground81_state t={0};
    for(int i=0;i<5;i++) ground81_step(&t,1);
    assert(ground81_phase(t)==1 && !ground81_step(&t,0));
    for(int i=0;i<5;i++) ground81_step(&t,1);
    for(int i=0;i<64;i++) {
        phase81=ground81_phase(t); allow81=1;
        assert(phase81=="12212112"[i/8]-'0');
        reset(1,0); terrain(1,10); terrain(2,10);
        assert(copies==3 && barriers==(phase81==2 ? 1 : 2));
        ground81_step(&t,1);
    }
    assert(!ground81_step(&t,1) && calls81==32 && count81[0]==32 && count81[1]==32);
    phase81=2;
    for(int i=0;i<3;i++) {
        fail=i==0; mask=i==1?3:7; allow81=i!=2;
        reset(1,0); terrain(1,10); assert(barriers==2 && calls81==32);
    }
    puts("V81 terrain: schedule, reuse, barriers and fallback passed");
    puts("V79 terrain: split, copy, hazard, cap, fallback and counter checks passed");
}
'''
with tempfile.TemporaryDirectory() as tmp:
    binary = Path(tmp) / "ground79"
    for flags in (["-O2"], ["-O1", "-fsanitize=address,undefined", "-fno-sanitize-recover=all", "-no-pie"]):
        subprocess.run(["cc", "-std=c11", *flags, "-Wall", "-Wextra", "-Werror",
                        "-I", vk, "-x", "c", "-", "-o", binary], input=code, text=True, check=True)
        subprocess.run([binary], check=True)
