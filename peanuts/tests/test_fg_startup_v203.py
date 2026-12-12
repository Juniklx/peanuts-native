#!/usr/bin/env python3
"""Exercise actual startup setter and lazy native initialization without Vulkan."""
from pathlib import Path
import subprocess, tempfile
root=Path(__file__).resolve().parents[2]
launch=(root/"android/app/src/main/cpp/nxlaunch.c").read_text()
native=(root/"dm/gfx/vk_android/vka_framegen.c").read_text()
start=launch.index("JNIEXPORT jint JNICALL Java_dev_nxnative_android_Native_start(")
end=launch.index("JNIEXPORT void JNICALL Java_dev_nxnative_android_Native_note",start)
body=launch[start:end]
assert body.index("setenv(kv, eq + 1, 1)") < body.index("fg_start_settings();") < body.index("g_win_ready = 1;") < body.index("pthread_create(&t,")
helper=launch[launch.index("static void fg_start_settings(void)"):start]
settings=native[native.index("static _Atomic int g_on"):native.index("int nxhost_framegen_status(")]
src=r'''
#define _POSIX_C_SOURCE 200809L
#include <assert.h>
#include <stdatomic.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#define VLOG(...) ((void)0)
''' + settings + helper + r'''
int main(void) {
    unsetenv("DM_LSFG"); unsetenv("DM_LSFG_MULT");
    unsetenv("DM_LSFG_TARGET"); unsetenv("DM_LSFG_FLOW");
    // Simulate a premature state query before final environment is applied.
    assert(nxhost_framegen_enabled()==0);
    setenv("DM_LSFG","1",1); setenv("DM_LSFG_MULT","2",1);
    setenv("DM_LSFG_TARGET","0",1); setenv("DM_LSFG_FLOW","60",1);
    assert(nxhost_framegen_enabled()==0);
    fg_start_settings();
    assert(nxhost_framegen_enabled()==1);
    assert(atomic_load(&g_mult)==2 && atomic_load(&g_target)==0 && atomic_load(&g_flow)==60);
    // Explicit disable and later live changes are respected.
    setenv("DM_LSFG","0",1); fg_start_settings();
    assert(nxhost_framegen_enabled()==0);
    nxhost_framegen_set(1,3,90,75);
    assert(nxhost_framegen_enabled()==1 && atomic_load(&g_mult)==3 &&
           atomic_load(&g_target)==90 && atomic_load(&g_flow)==75);
    nxhost_framegen_set(0,2,0,60);
    assert(nxhost_framegen_enabled()==0);
    puts("FG-V20.3 startup regression passed");
    return 0;
}
'''
with tempfile.TemporaryDirectory() as d:
    p=Path(d); (p/"t.c").write_text(src)
    subprocess.run(["cc","-std=c11","-O2","-pthread",str(p/"t.c"),"-o",str(p/"t")],check=True)
    subprocess.run([str(p/"t")],check=True)
