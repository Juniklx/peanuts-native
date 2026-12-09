# PEANUTS: exercise the production present scheduling block with controlled queue delays.
"""A present deadline must use readiness after GPU and queue waits."""
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[3]


class PresentDeadline(unittest.TestCase):
    @unittest.skipUnless(shutil.which('cc'), 'C compiler required')
    def test_post_submit_deadline_and_error_paths(self):
        source = (ROOT / 'dm/gfx/vk_android/vka_present.c').read_text()
        timing_at = source.index('uint64_t want = 0, period =', source.index('static int present_one('))
        timing_end = source.index('// The frame done on the GPU', timing_at) if timing_at < source.index('// The frame done on the GPU') else 0
        submit_at = source.index('void vka_qhold_add(int k, uint64_t ns); uint64_t th0 = now_ns();')
        end = source.index('    g_fr[k].held = im;', submit_at)
        # Include an early scheduling block when testing the old ordering, so
        # the same harness reproduces its stale deadline rather than duplicating
        # the corrected algorithm in the test.
        early = source[timing_at:timing_end] if timing_at < submit_at else ''
        tail = source[submit_at:end]
        preamble = r'''
#include <assert.h>
#include <stdint.h>
#include <stddef.h>
#include <stdatomic.h>
#include "dm/gfx/vk_android/vka_panel.h"
#include "dm/gfx/vk_android/vka_fg_present_ids.h"
typedef int VkResult;
enum { VK_SUCCESS = 0, VK_SUBOPTIMAL_KHR = 1000001003, VK_ERROR_DEVICE_LOST = -4, VK_STRUCTURE_TYPE_PRESENT_TIMES_INFO_GOOGLE = 1,
       VK_STRUCTURE_TYPE_PRESENT_INFO_KHR = 2 };
typedef struct { uint32_t presentID; uint64_t desiredPresentTime; } VkPresentTimeGOOGLE;
typedef struct { int sType; const void *pNext; unsigned swapchainCount; const VkPresentTimeGOOGLE *pTimes; } VkPresentTimesInfoGOOGLE;
typedef struct { int sType; const VkPresentTimesInfoGOOGLE *pNext; unsigned waitSemaphoreCount;
    const int *pWaitSemaphores; unsigned swapchainCount; const int *pSwapchains; const uint32_t *pImageIndices; } VkPresentInfoKHR;
static struct { int q, qmu, display_timing; } V = {1, 1, 1};
static struct { int fence; } g_fr[1];
static int g_sdone[1], g_swap, g_fg_on, g_fg_ids_on;
static vkfg_ids g_fg_ids;
static uint64_t g_refresh_ns = 8437500, g_last_desired;
static vkpanel g_panel;
static vkgrid g_grid;
static _Atomic uint32_t g_grid_timed, g_grid_late, g_grid_presents;
static _Atomic uint64_t g_presentation_deadline; // PEANUTS: current display metadata
static uint64_t test_now, queue_delay, wait_delay, deadline;
static uint64_t test_ticket = 7;
static double test_hold;
static int submit_error, present_error, hung, submitted, presented, unlocked;
int nxhost_fps_limit_get(void);
static uint64_t now_ns(void) { return test_now; }
static int vka_hung(void) { return hung; }
#define VKA_ENV(k, fallback) (fallback)
#define VLOG(...) ((void)0) /* PEANUTS: diagnostic sink absent from this clock fixture. */
static void pthread_mutex_unlock(int *mu) { assert(mu == &V.qmu); unlocked++; }
void vka_qhold_add(int k, uint64_t ns) { (void)k; (void)ns; }
static VkResult submit(int q, int n, const void *si, int fence) {
    (void)q; (void)n; (void)si; (void)fence;
    assert(!unlocked); submitted++; test_now += queue_delay; return submit_error;
}
static VkResult present(int q, const VkPresentInfoKHR *pi) {
    (void)q; assert(submitted && !unlocked && pi->pNext);
    const VkPresentTimeGOOGLE *pt = pi->pNext->pTimes;
    if (g_fg_ids_on) {
        assert(pt->presentID && pt->presentID == g_fg_ids.next);
        const vkfg_id_entry *e = &g_fg_ids.e[pt->presentID % VKFG_ID_RING];
        assert(e->ticket == test_ticket && e->generated == !test_ticket);
    } else assert(pt->presentID == test_ticket);
    deadline = pt->desiredPresentTime;
    assert(deadline >= test_now); presented++; return present_error;
}
static struct { VkResult (*vkQueueSubmit)(int, int, const void *, int);
    VkResult (*vkQueuePresentKHR)(int, const VkPresentInfoKHR *); } vk = {submit, present};
typedef struct { double period, hold; uint64_t ticket; const void *src; } item;
static void exercise(void) {
    item value = {1. / 120, test_hold, test_ticket, test_ticket ? NULL : &test_ticket}; const item *it = &value;
    uint32_t idx = 0; unsigned k = 0; int si = 0; VkResult r;
'''
        body = early + '\n    test_now += wait_delay;\n' + tail + '\n    (void)pr;\n}\n'
        cases = r'''
int nxhost_fps_limit_get(void) { return 30; }
static void reset(void) {
    const uint64_t anchor = 1000000000;
    g_panel.period = g_refresh_ns; g_panel.last = anchor;
    g_grid.last = anchor; g_last_desired = 0;
    g_grid_timed = g_grid_late = g_grid_presents = 0;
    test_now = anchor + 2000000; queue_delay = wait_delay = deadline = 0;
    submit_error = present_error = hung = submitted = presented = unlocked = 0;
    g_fg_on = g_fg_ids_on = 0; vkfg_ids_reset(&g_fg_ids); test_ticket = 7; test_hold = 0;
}
int main(void) {
    // The next four-refresh target is 33.75 ms after the anchor. A wait
    // consumes its half-refresh submission margin; the old code gave the
    // compositor an already elapsed deadline and still counted zero late.
    for (int phase = 0; phase < 3; phase++) {
        reset();
        wait_delay = phase == 0 ? 30000000 : phase == 2 ? 20000000 : 0;
        queue_delay = phase == 1 ? 30000000 : phase == 2 ? 10000000 : 0;
        exercise();
        assert(submitted == 1 && presented == 1 && unlocked == 1);
        assert(g_grid_timed == 1 && g_grid_presents == 1 && g_grid_late == 1);
    }
    reset(); exercise();
    assert(g_grid_late == 0 && deadline == 1000000000 + 4 * g_refresh_ns - g_refresh_ns / 2);
    // PEANUTS: the API timestamp is still future, but Android's 11.333 ms queue deadline has elapsed for the old target.
    reset(); g_presentation_deadline = 11333333; test_now = 1000000000 + 27000000; exercise();
    assert(g_grid_late == 1 && g_grid.last >= test_now + g_presentation_deadline);
    g_presentation_deadline = 0;
    // FG-V1: 30 Hz game on measured 60.03 Hz output. Real/generated share a grid;
    // neither gets the 30 FPS limiter's two-refresh period while interpolating.
    reset(); g_refresh_ns = g_panel.period = 16658337; g_fg_on = 1; test_hold = 1. / 60;
    test_ticket = 0; exercise(); uint64_t first = g_grid.last;
    assert(first && g_grid_timed == 1 && g_grid_presents == 1);
    submitted = presented = unlocked = 0; test_ticket = 7; exercise();
    assert(g_grid.last == first + g_panel.period && g_grid_timed == 2 && g_grid_presents == 2);
    // FG-V6: actual production scheduling block uses independent nonzero IDs
    // while retaining real-frame tickets; accepted and rejected presents differ.
    reset(); g_fg_on = g_fg_ids_on = 1; test_hold = 1. / 60;
    test_ticket = 0; exercise(); uint32_t gen_id = g_fg_ids.next;
    assert(gen_id && g_fg_ids.accepted[1] == 1 && g_fg_ids.pending[1] == 1);
    submitted = presented = unlocked = 0; test_ticket = 7; exercise();
    uint32_t real_id = g_fg_ids.next;
    assert(real_id != gen_id && g_fg_ids.accepted[0] == 1);
    const vkfg_id_entry *e = vkfg_id_report(&g_fg_ids, real_id, g_grid.last, g_panel.period);
    assert(e && e->ticket == 7 && !e->generated);
    submitted = presented = unlocked = 0; test_ticket = 8; present_error = -1; exercise();
    assert(g_fg_ids.failed[0] == 1 && g_fg_ids.accepted[0] == 1);
    // FG-V7: on a 120Hz phone, 60FPS output holds two physical refreshes.
    g_refresh_ns = 8325700;
    reset(); g_fg_on = g_fg_ids_on = 1; test_hold = 2.0 * g_refresh_ns / 1e9;
    test_ticket = 0; exercise(); uint64_t phone_first = g_grid.last;
    submitted = presented = unlocked = 0; test_ticket = 7; exercise();
    assert(g_grid.last == phone_first + 2 * g_panel.period);
    submitted = presented = unlocked = 0; test_ticket = 8; exercise();
    assert(g_grid.last == phone_first + 4 * g_panel.period);
    assert(g_fg_ids.accepted[0] == 2 && g_fg_ids.accepted[1] == 1);
    g_refresh_ns = 8437500;
    reset(); submit_error = -1; exercise();
    assert(submitted == 1 && !presented && unlocked == 1 && !g_grid_presents);
    reset(); hung = 1; exercise();
    assert(!submitted && !presented && unlocked == 1 && !g_grid_presents);
    return 0;
}
'''
        with tempfile.TemporaryDirectory() as td:
            src, exe = Path(td) / 'present.c', Path(td) / 'present'
            src.write_text(preamble + body + cases)
            compiled = subprocess.run(['cc', '-std=c11', '-Wall', '-Wextra', '-Werror', '-I', str(ROOT), str(src), '-o', str(exe)], capture_output=True, text=True)
            self.assertEqual(compiled.returncode, 0, compiled.stderr)
            ran = subprocess.run([str(exe)], capture_output=True, text=True)
            self.assertEqual(ran.returncode, 0, ran.stderr)


if __name__ == '__main__':
    unittest.main()
