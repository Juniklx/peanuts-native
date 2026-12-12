#!/usr/bin/env python3
"""Check V21 integration guards and alignment equivalence on host."""
from pathlib import Path
import subprocess,tempfile
root=Path(__file__).resolve().parents[2]
vk=root/"dm/gfx/vk_android"
s=(vk/"vka_draw.c").read_text()
assert 'Single-pass fast path when layout and descriptor count match' in s
assert 'g_draw_push_delta = VKA_ENV("DM_VK_PUSH_DELTA", draw_delta_default())' in s
assert 'VK_DRIVER_ID_MESA_TURNIP || V.driver_id == VK_DRIVER_ID_QUALCOMM_PROPRIETARY' in s
assert 'g_stage_hot_v105 && !(diag & 3u)' in s
assert '!atomic_load_explicit(&g_nsbw, memory_order_relaxed)' in s
assert 'if (ok && ((diag & 1u) || atomic_load_explicit(&g_nsbw, memory_order_relaxed)))' in s
assert 'vka_tbuf_sb_tb(r[i].size, VKA_ENV("DM_VK_SB_GW", DM_GAME_SB_GW))' in s
assert 'vka_tex_gw_tbuf_pending(0, UINT64_MAX)' in s
assert 'g_stage_fast ? v21_aligned(addr, o, V.ub_align)' in s
# Direct UBO specialization must use the exact existing resolver and fallback.
a=s.index('if (g_stage_hot_v105 && !(diag & 3u)')
b=s.index('int ok = 1;',a)
hot=s[a:b]
assert 'ubo_desc(r[i].addr, r[i].size, bi)' in hot
assert '(VkDescriptorBufferInfo){VK_NULL_HANDLE, 0, VK_WHOLE_SIZE}' in hot
assert '(VkDescriptorBufferInfo){g_zero.buf, g_zero.off, 65536}' in hot
assert 'w->pBufferInfo = bi;' in hot and 'g_w.n++;' in hot and 'continue;' in hot
src=r'''
#include "vka_desc_fast_v21.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
int main(void) {
    assert(!v21_aligned(0,0,0));
    uint64_t seed=UINT64_C(0xf451ba9a2b0a007f);
    for (unsigned k=0;k<64;k++){
        uint64_t a=UINT64_C(1)<<k;
        for(unsigned j=0;j<1000;j++){
            seed=seed*UINT64_C(6364136223846793005)+1;
            uint64_t x=seed,y=seed^(seed>>13);
            if(j%3==0)x&=~(a-1);
            if(j%5==0)y&=~(a-1);
            assert(v21_aligned(x,y,a)==(!(x%a)&&!(y%a)));
        }
    }
    for(uint64_t a=1;a<257;a++)for(uint64_t x=0;x<257;x++)
        assert(v21_aligned(x,a*2,a)==(!(x%a)));
    assert(v21_aligned(UINT64_MAX,UINT64_MAX,1));
    puts("FG-V21 descriptor alignment equivalence passed");
}
'''
with tempfile.TemporaryDirectory() as d:
    p=Path(d);(p/"test.c").write_text(src)
    subprocess.run(["cc","-std=c11","-O2","-Wall","-Wextra","-Werror","-I",str(vk),str(p/"test.c"),"-o",str(p/"test")],check=True)
    subprocess.run([str(p/"test")],check=True)
print("FG-V21 descriptor integration guards passed")
