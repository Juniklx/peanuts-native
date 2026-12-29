"""Exercise the production V90 split, frame ownership, counters and schedule."""
from pathlib import Path
import subprocess
import tempfile

vk = Path(__file__).resolve().parents[2] / 'engine/gfx/vk_android'
exe = (vk / 'vka_exec.c').read_text()
draw = (vk / 'vka_draw.c').read_text()
perf = (vk / 'vka_perf.c').read_text()
code = r'''
#include "vka_tail90.h"
#include <assert.h>
#include <stdatomic.h>
#include <stdio.h>
#include <pthread.h>
#include <string.h>
static int g_cb=1, g_nx, g_chunk_draws=125, g_target76=150, g_pass80, split, test_pass=125, open_pass=1;
static uint64_t vka_n_rp=5, g_stat_draws=150, g_chunk_d0;
static struct image { uint64_t serial; } image={2793};
static struct {
    int on,area_cut,swrite,bar_pending,c_dc,oqsys,df,sf,rsc;
    unsigned full_w,full_h,ncolor,cf[1],layers,samples;
    struct image *catt[1];
} R={.on=1,.rsc=1,.full_w=2400,.full_h=1350,.ncolor=1,.cf={64},.layers=1,.samples=1,.catt={&image}};
#define vka_rp_split_ok(a,b) (!open_pass)
#define vka_rp_open_for(a,b) open_pass
#define vka_ground_hold79(d,e,l) 0
#define vka_gp_split() split
#define VKA_ENV(k,d) (!strcmp(k,"DM_VK_CHUNK_PASS") ? test_pass : 0)
#define VLOG(...) do { if (0) printf(__VA_ARGS__); } while(0)
static void vka_rp_end(void) { R.on=0; }
static void chunk(void) { ++g_nx; }
'''
code += perf[perf.index("static _Atomic int phase90;"):perf.index("static _Atomic int phase87;")]
code += draw[draw.index("static tail90_state tail90;"):draw.index("\n}",draw.index("void vka_tail90_frame("))+2]
code += draw[draw.index("static int target90("):draw.index("int vka_rp_depth(")]
code += "static int vka_rp_depth(uint32_t *w, uint32_t *h) { *w=R.full_w; *h=R.full_h; return R.df || R.sf; }"
code += next(l for l in exe.splitlines() if l.startswith("enum { NCHUNK ="))
start = exe.index("static inline void chunk_check(void)")
code += exe[start:exe.index('\n}',start)+2]
code += r'''
int main(void) {
    uint64_t vs=UINT64_C(0x5e9f57168d89a543), fs=UINT64_C(0xbd7ffdd435c6c3bc);
    phase90=1; vka_tail90_frame(100);
    tail90_draw(&tail90,5,64,2793,vs,fs);
    g_nx=1; chunk_check(); assert(g_nx==2 && !R.on);
    phase90=2; vka_tail90_frame(101);
    assert(total90[0].candidates==1 && total90[0].holds==0 && !tail90.serial);
    R.on=1;
    tail90_draw(&tail90,5,64,2793,vs,fs+1); assert(!vka_tail90_hold(0));
    tail90_draw(&tail90,5,64,2793,vs,fs);
    phase90=3; vka_tail90_frame(101); assert(tail90.block==2);
    image.serial=28; assert(!vka_tail90_hold(0)); image.serial=2793;
    R.swrite=1; assert(!vka_tail90_hold(0)); R.swrite=0;
    R.full_w=2000; assert(!vka_tail90_hold(0)); R.full_w=2400;
    R.df=124; assert(!vka_tail90_hold(0)); R.df=0;
    g_nx=0; chunk_check(); assert(g_nx==1);
    R.on=1; test_pass=149; chunk_check(); assert(g_nx==2); test_pass=125;
    R.on=1; for(int i=0;i<64;i++) { g_stat_draws=150+i; chunk_check(); assert(g_nx==2 && R.on); }
    ++g_stat_draws; chunk_check(); assert(g_nx==3 && !R.on);
    R.on=1; ++vka_n_rp; assert(!vka_tail90_hold(0));
    tail90_draw(&tail90,6,64,2793,11,22);
    assert(vka_tail90_hold(0));
    tail90_draw(&tail90,7,43,2,UINT64_C(0xe4b5b0967a3cd0b3),UINT64_C(0xecb4242efaf4042b));
    assert(!vka_tail90_hold(0));
    vka_tail90_frame(102);
    assert(total90[1].holds==65 && total90[1].capped==1 && total90[1].passes==2);
    assert(total90[1].consumers==1 && total90[1].producers==1);
    batch87_trial t={0}; int valid;
    for(int i=0;i<5;i++) batch87_step(&t,1,2900,&valid);
    assert(!batch87_step(&t,1,1536,&valid) && !valid);
    for(int i=0;i<37;i++) batch87_step(&t,1,2700,&valid);
    assert(t.ab.block==4 && valid);
    puts("V90 frame, shader, output, first chunk, cutoff, ABBA and recovery passed");
}
'''
with tempfile.TemporaryDirectory() as tmp:
    binary = Path(tmp) / "tail90"
    for flags in (['-O2'], ['-O1', '-no-pie', '-fsanitize=address,undefined',
                            '-fno-sanitize-recover=all']):
        subprocess.run(['cc', '-std=c11', '-pthread', '-Wall', '-Wextra', '-Werror', *flags,
                        '-I', vk, '-x', 'c', '-', '-o', binary], input=code, text=True, check=True)
        subprocess.run([binary], check=True)
