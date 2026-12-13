"""Compile the actual replay lookup with a mock map and live, replaceable handles."""
from pathlib import Path
import subprocess
import tempfile

vk = Path(__file__).resolve().parents[2] / "dm/gfx/vk_android"
s = (vk / "vka_pso.c").read_text()
assert "vka_pso_key_begin();" in (vk / "vka_draw.c").read_text()
lookup = s[s.index("static inline VkPipeline gval_use("):
           s.index("// PEANUTS begin: the pipeline of the last vka_gfx_pipeline call")]
src = r'''
#include <assert.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdio.h>
#include "vka_gkey.h"
#define VKA_NSTAGE 8
#define VK_NULL_HANDLE 0
#define VLOG(...) ((void)0)
static int test_fast, test_ways, log_on = 1, g_last_pending;
#define VKA_ENV(name,def) (!strcmp(name,"DM_VK_PSO_KEY_FAST") ? test_fast : !strcmp(name,"DM_VK_PSO_RECENT") ? test_ways : log_on)
static _Atomic unsigned g_hy_draws, g_as_skips;
typedef unsigned vka_shader;
typedef uintptr_t VkPipelineLayout;
typedef uintptr_t VkPipeline;
typedef struct { VkPipelineLayout layout; } vka_layout;
typedef struct { VkPipeline p; unsigned char linked, busy; } gval;
typedef struct { vka_shader *sh[VKA_NSTAGE]; VkPipelineLayout layout; vka_gkey k; } gkey_full;
static gval values[32];
static unsigned calls;
static uint64_t fnv(const void *p, size_t n, uint64_t h) {
    assert(p && n);
    return h;
}
static gval *gfx_obtain(const gkey_full *fk, uint64_t hash, size_t len, vka_shader *const *sh,
                        const vka_layout *lay, const vka_gkey *k, int prewarm, int *made) {
    gkey_full ref;
    memset(&ref, 0, sizeof ref);
    memcpy(ref.sh, sh, sizeof ref.sh);
    ref.layout = lay->layout;
    memcpy(&ref.k, k, k->vin_static ? sizeof *k : offsetof(vka_gkey, va));
    assert(!memcmp(&ref, fk, sizeof ref) && hash && !prewarm);
    assert(len == (k->vin_static ? sizeof ref : offsetof(gkey_full, k.va)));
    *made = 0;
    ++calls;
    return &values[k->cfmt[0]];
}
''' + lookup + r'''
int main(void) {
    vka_shader shader = 1, *sh[VKA_NSTAGE] = {0};
    vka_layout lay = {1};
    vka_gkey k = {0};
    for (int i=0; i<32; ++i) values[i].p = 100+i;
    #define DRAW(id) (k.cfmt[0]=(id), vka_gfx_pipeline(sh, &lay, &k))
    for (test_fast=0; test_fast<=1; ++test_fast) {
        for (test_ways=1; test_ways<=4; test_ways+=3) {
            vka_pso_key_begin();
            calls = 0;
            assert(DRAW(1)==101 && DRAW(1)==101 && calls==1);
            assert(DRAW(2)==102 && DRAW(1)==101 && calls==(test_ways==4 ? 2u : 3u));
            assert(last_g==&values[1] && pso_repeat==1 && pso_recent==(test_ways==4));
            unsigned n = calls;
            k.va[31].used ^= 1;
            assert(DRAW(1)==101 && calls==n);
            k.vin_static=1;
            DRAW(1);
            k.vb[32].stride++;
            DRAW(1);
            k.tex_s[4]++;
            DRAW(1);
            sh[7] = sh[7] ? NULL : &shader;
            DRAW(1);
            ++lay.layout;
            DRAW(1);
            k.vin_static=0;
            DRAW(1);
            assert(calls==n+6);
            values[3].p=0; values[3].busy=1;
            assert(!DRAW(3) && g_last_pending && last_g==&values[3]);
            DRAW(4);
            n=calls;
            assert(!DRAW(3) && calls==n+1 && last_g==&values[3] && g_last_pending);
            values[3].busy=0;
            DRAW(4);
            n=calls;
            assert(!DRAW(3) && calls==n+1 && !g_last_pending);
            values[3].p=103;
            assert(DRAW(3)==103);
            DRAW(4);
            values[3].p=555; values[3].linked=1;
            unsigned prev = g_hy_draws;
            assert(DRAW(3)==555 && g_hy_draws==prev+1 && last_g==&values[3]);
            values[3].linked=0; values[3].p=103;
            for(unsigned i=0;i<100000;i++){
                unsigned id=(i*13u ^ (i>>4))%17u;
                assert(DRAW(id)==100+id && last_g==&values[id]);
            }
            vka_pso_key_begin();
            assert(!pso_repeat && !pso_recent && !pso_full);
        }
    }
    test_ways=9; test_fast=1; vka_pso_key_begin();
    assert(!last_g && !pso_last && pso_ways==1);
    test_ways=4; vka_pso_key_begin(); calls=0;
    for(unsigned i=0;i<4;i++) DRAW(i);
    for(unsigned i=0;i<4;i++) DRAW(i);
    assert(calls==4);
    DRAW(4); DRAW(0);
    assert(calls==6);
    puts("FG-V22 PSO lookup checks passed");
}
'''
with tempfile.TemporaryDirectory() as tmp:
    exe = Path(tmp) / "pso"
    subprocess.run(["cc","-std=c11","-O2","-Wall","-Wextra","-Werror","-I",str(vk),
                    "-x","c","-","-o",str(exe)], input=src, text=True, check=True)
    subprocess.run([str(exe)], check=True)
