"""Exercise the production pass mask and compare with exact pointer scans."""
from pathlib import Path
import subprocess
import tempfile

vk = Path(__file__).resolve().parents[2] / "engine/gfx/vk_android"
tex = (vk / "vka_tex_desc.c").read_text()
perf = (vk / "vka_perf.c").read_text()
code = r"""
#include <assert.h>
#include <stdatomic.h>
#include <stdint.h>
#include <pthread.h>
#include <stdlib.h>
#include "vka_feedback85.h"
#include "vka_retry84.h"
typedef struct { uint64_t data[8]; } vka_img;
"""
code += perf[perf.index("static _Atomic int phase85;"):perf.index("// Exchange whole submission counts")]
code += tex[tex.index("static vka_img *g_fb_im[9]"):tex.index("// a mip-chain pass")]
code += tex[tex.index("static int in_fb(const vka_img *im) {"):tex.index("// Texture ID id stands")]
code += r"""
static vka_img pool[513];
int main(void) {
    vka_img *ims[12]={pool};
    uint32_t levels[12]={3};
    vka_tex_feedback(ims,levels,1);
    phase85=1; vka_feedback85_begin();
    assert(in_fb85(pool,&counts85.views));
    assert(!in_fb85(pool+1,&counts85.views) && !counts85.skipped);
    phase85=2; vka_feedback85_begin();
    assert(totals85[0].views==2 && totals85[0].attached==1);
    assert(in_fb85(pool,&counts85.combined));
    unsigned collisions=0;
    for (int i=1;i<513;i++) if (bit85(pool+i)==bit85(pool)) {
        ++collisions;
        assert(!in_fb85(pool+i,&counts85.views) && !counts85.skipped);
    }
    assert(collisions);
    srand(85);
    for(int k=0;k<20000;k++) {
        int n=k%13;
        for(int i=0;i<n;i++) { ims[i]=pool+rand()%513; levels[i]=rand()%8; }
        vka_tex_feedback(ims,levels,n);
        for(int i=0;i<n && i<9;i++) {
            assert(in_fb85(ims[i],&counts85.hazards) && g_fb_lv[i]==levels[i]);
        }
        for(int i=0;i<25;i++) {
            const vka_img *im=pool+rand()%513;
            assert(in_fb85(im,&counts85.combined)==in_fb(im));
        }
    }
    assert(counts85.skipped && counts85.attached);
    vka_tex_feedback(NULL,NULL,0);
    assert(!mask85 && !in_fb85(pool,&counts85.views));
    phase85=0; vka_feedback85_begin();
    assert(totals85[1].skipped && !filter85 && !counts85.skipped);
    ground81_state trial={0};
    for(int i=0;i<37;i++) {
        phase85=retry84_step(&trial,1);
        vka_feedback85_begin();
        assert(filter85==retry84_enabled(phase85));
    }
    assert(!block85 && trial.block==4);
}
"""
with tempfile.TemporaryDirectory() as tmp:
    binary = Path(tmp) / "feedback85"
    for flags in (["-O2"], ["-O1", "-fsanitize=address,undefined", "-fno-sanitize-recover=all", "-no-pie"]):
        subprocess.run(["cc", "-std=c11", *flags, "-Wall", "-Wextra", "-Werror", "-pthread",
                        "-I", vk, "-x", "c", "-", "-o", binary], input=code, text=True, check=True)
        subprocess.run([binary], check=True)
print("V85: 500000 membership checks, collisions, levels, pass changes and ABBA passed")
