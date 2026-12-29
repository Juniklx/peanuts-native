"""Check part schedules, completed GPU ticks and delayed slot attribution."""
from pathlib import Path
import subprocess
import tempfile

vk = Path(__file__).resolve().parents[2] / "engine/gfx/vk_android"
perf = (vk / "vka_perf.c").read_text()
exe = (vk / "vka_exec.c").read_text()
code = r"""
#include <assert.h>
#include <stdatomic.h>
#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include "vka_overlap86.h"
"""
code += perf[perf.index("static _Atomic int phase86;"):perf.index("static _Atomic int phase85;")]
code += r"""
static overlap86_slot slots86[1];
static int g_target76, g_nx;
static uint64_t g_sub_t0=100;
static uint64_t now_ns(void) { return 100+g_nx*10; }
static void part(unsigned k) {
"""
code += exe[exe.index("    if (slots86[k].block) {"):exe.index("    g_chunk_d0 = g_stat_draws; g_n_chunks++;")]
code += r"""
}
static void tick(void) {
    static ground81_state queue86;
    static unsigned missing86;
    int run86=1, th=1;
    double nf=40, s=1;
    uint64_t draws=184000;
    struct { uint64_t draws0; } P={0};
    unsigned f=10;
#define VLOG(...) do { if(0) printf(__VA_ARGS__); } while(0)
"""
code += perf[perf.index("    if (run86) {"):perf.index("    if (run85) {")]
code += r"""
}
int main(void) {
    for (int block=0;block<=4;block++) for(int target=126;target<=187;target++) {
        slots86[0]=(overlap86_slot){.block=block,.target=target};
        g_target76=target;
        unsigned total=0;
        for(g_nx=1;g_nx<=30;g_nx++) {
            part(0);
            int d=retry84_enabled(block)?target/10:0;
            assert(g_target76==target+(g_nx<=20?d:-2*d));
            total+=g_target76;
        }
        assert(total==(unsigned)target*30);
        assert(!block || (slots86[0].first_ns==10 && slots86[0].late_start_ns==310));
    }
    assert(overlap86_target(150,31)==150 && overlap86_target(125,21)==125);
    uint64_t t[66];
    for(int i=0;i<33;i++) { t[i*2]=i*10; t[i*2+1]=i*10+8; }
    overlap86_stats a={0};
    overlap86_slot slot={1,150,1000000,123,3000000,4600};
    assert(overlap86_add(&a,&slot,t,33,1e6));
    assert(a.n==1 && a.capped==1 && a.parts==33 && a.first==1 && a.late==3);
    assert(a.gap[0]==20 && a.gap[1]==20 && a.gap[2]==24);
    assert(a.busy[0]==88 && a.busy[1]==80 && a.busy[2]==96);
    assert(!overlap86_add(&a,&slot,t,21,1) && !overlap86_add(&a,&slot,t,34,1));
    t[2]=7;
    a=(overlap86_stats){0};
    assert(overlap86_add(&a,&slot,t,31,1e6) && a.busy[0]==90 && a.gap[0]==18);
    t[3]=4;
    assert(!overlap86_add(&a,&slot,t,31,1e6) && a.n==1);
    t[3]=18;
    for(int i=0;i<5;i++) tick();
    for(int b=1;b<=4;b++) {
        for(int i=0;i<8;i++) {
            assert(vka_overlap86_block()==b);
            slot.block=b;
            for(int j=0;j<40;j++) vka_overlap86_record(&slot,t,31,1);
            if (i==0 && b>1) { slot.block=b-1; vka_overlap86_record(&slot,t,31,1); assert(totals86[b-2].n==1); }
            tick();
        }
    }
    assert(!vka_overlap86_block());
}
"""
with tempfile.TemporaryDirectory() as tmp:
    binary = Path(tmp) / "overlap86"
    for flags in (["-O2"], ["-O1", "-fsanitize=address,undefined", "-fno-sanitize-recover=all", "-no-pie"]):
        subprocess.run(["cc", "-std=c11", *flags, "-Wall", "-Wextra", "-Werror", "-pthread",
                        "-I", vk, "-x", "c", "-", "-o", binary], input=code, text=True, check=True)
        subprocess.run([binary], check=True)
print("V86: schedule, GPU gaps, overlaps, delayed slots and restoration passed")
