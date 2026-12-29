"""Run the production split decision with simulated render-pass boundaries."""
from pathlib import Path
import subprocess
import tempfile

vk = Path(__file__).resolve().parents[2] / 'engine/gfx/vk_android'
src = (vk / 'vka_exec.c').read_text()
start = src.index("static inline void chunk_check(void)")
code = r'''
#include "vka_chunk76.h"
#include "vka_sweep80.h"
static int profile_test, g_pass80;
int vka_sweep_profile80(void) { return profile_test; }
#include <assert.h>
#include <string.h>
#include <stdio.h>
static int g_cb, g_nx, g_chunk_draws, g_target76, g_balance76, cont;
static int base, pass, enabled, open_pass, boundary, ends;
static uint32_t width;
static uint64_t g_stat_draws, g_chunk_d0, vka_n_rp;
static struct { uint64_t prior_draws76; int rt, has_rt; } S;
static int option(const char *key) {
    if (!strcmp(key, "DM_VK_CHUNK")) return base;
    if (!strcmp(key, "DM_VK_CHUNK_PASS")) return pass;
    if (!strcmp(key, "DM_VK_CHUNK_BALANCE_V76")) return enabled;
    return 0;
}
#define VKA_ENV(k,d) option(k)
#define VLOG(...) ((void)dep)
#define vka_gp_split() 0
#define vka_tail90_hold(extra) 0
#define vka_ground_hold79(d,extra,limit) 0
#define vka_rp_split_ok(a,b) boundary
#define vka_rp_open_for(a,b) open_pass
static int vka_rp_depth(uint32_t *w, uint32_t *h) { *w=*h=width; return 0; }
static void vka_rp_end(void) { ++ends; }
static void chunk(void) { ++g_nx; g_chunk_d0=g_stat_draws; }
'''
code += next(l for l in src.splitlines() if l.startswith("enum { NCHUNK ="))
code += "\nstatic void begin(void) {\n"
code += src[src.index('    g_chunk_draws = VKA_ENV'):src.index('    g_t_begin += now_ns() - tb0;', src.index('    g_chunk_draws = VKA_ENV'))]
code += '}\n' + src[start:src.index('\n}',start)+2]
code += r'''
static unsigned simulate(int on, int draws) {
    enabled=on; ends=0; g_stat_draws=0;
    begin();
    for (int i=0;i<draws;++i) {
        chunk_check();
        assert(g_nx<=NCHUNK && g_nx==ends);
        if (i<base && base==pass) assert(!g_nx);
        if (i==base && g_cb && boundary && base==pass && base>0) assert(g_nx==1);
        ++g_stat_draws;
    }
    return (unsigned)(g_stat_draws-g_chunk_d0);
}
int main(void) {
    assert(NCHUNK==32);
    assert(vka_chunk_target76(125,125,32,4125)==125);
    assert(vka_chunk_target76(125,125,32,4620)==150);
    assert(vka_chunk_target76(125,125,32,UINT64_MAX)==187);
    assert(vka_chunk_target76(INT_MAX,INT_MAX,32,UINT64_MAX)==INT_MAX);
    assert(vka_chunk_target76(125,125,2,5000)==125);
    assert(vka_chunk_target76(0,0,32,5000)==0);
    assert(vka_chunk_target76(-1,-1,32,5000)==-1);
    base=pass=125; g_cb=boundary=1; S.prior_draws76=4620;
    assert(simulate(0,4620)==620 && g_nx==32);
    assert(simulate(1,4620)==145 && g_nx==30);
    cont=1; assert(simulate(1,4620)==620); cont=0;
    g_cb=0; assert(simulate(1,4620)==4620); g_cb=1;
    pass=0; assert(simulate(1,4620)==620);
    boundary=0; open_pass=1; width=2048;
    assert(simulate(1,4620)==4620);
    pass=125; assert(simulate(1,4620)==145);
    width=4096; assert(simulate(1,4620)==4620);
    width=2048; open_pass=0; assert(simulate(1,4620)==4620);
    open_pass=1;
    for (int n=0;n<=12000;n+=7) {
        S.prior_draws76=n;
        unsigned tail=simulate(1,n);
        assert(g_target76>=base && g_target76<=187);
        if (n<=5700) assert(tail<=(unsigned)g_target76);
        if (n<=4125) assert(g_target76==base);
    }
    sweep80 s={0};
    for(int i=0;i<5;i++) advance80(&s,1);
    assert(profile80(s)==1 && !advance80(&s,0));
    for(int i=0;i<5;i++) advance80(&s,1);
    int limits[]={125,125,150,175,200,125};
    for(int b=0;b<12;b++) {
        int p=b<6?b+1:12-b;
        profile_test=profile80(s);
        assert(profile_test==p);
        enabled=1; S.prior_draws76=4620; begin();
        assert(g_chunk_draws==limits[p-1] && g_pass80==(p==6?200:g_chunk_draws));
        assert(g_target76==(p==1?150:g_chunk_draws));
        g_stat_draws=g_chunk_d0+g_pass80-1; chunk_check(); assert(!g_nx);
        ++g_stat_draws; chunk_check(); assert(g_nx==1);
        pass=175; begin(); assert(!g_pass80 && g_chunk_draws==125); pass=125;
        for(int j=0;j<6;j++) advance80(&s,1);
    }
    assert(s.block==12 && !advance80(&s,1));
    puts("FG-V80: sweep, interruptions, overrides and restoration passed");
    puts("FG-V76: split limits, first part, pass guards, overrides and tail bounds passed");
}
'''
with tempfile.TemporaryDirectory() as tmp:
    binary = Path(tmp) / "chunk"
    for flags in (['-O2'], ['-O1', '-no-pie', '-fsanitize=address,undefined',
                            '-fno-sanitize-recover=all']):
        subprocess.run(['cc', '-std=c11', '-Wall', '-Wextra', '-Werror', *flags,
                        '-I', vk, '-x', 'c', '-', '-o', binary], input=code, text=True, check=True)
        subprocess.run([binary], check=True)
