// FG-V29: passive, near-frame measurements. No texture lookups, readbacks,
// new GPU commands, per-draw hooks or changes to the selected resolution.
#include "vka_drs29.h"
static void drs29_pass(vka_img *const *im, const uint32_t *lv, int forced) {
    static vk29_trace trace;
    if (!vk29_scale(vka_rs_q) || !VKA_ENV("DM_VK_BOTW_TRACE_V29",0)) {
        trace.active=0;
        return;
    }
    vk29_event e;
    if (vk29_begin(&trace,vka_frame(),&e,vka_rs_q)) {
        vk29_result a=e.result;
        VLOG("FG-V29 DRS: %s frame %llu q=%u guest=%ux%u scene=%ux%u half=%ux%u since=%llu measured=%u changes=%u missing_scene=%u forced=%u native=%u scaled=%u other=%u",
             e.summary ? "window" : "event", (unsigned long long)e.frame, (unsigned)vka_rs_q,
             a.guest,a.guest*9/16,a.w,a.h,a.hw,a.hh,(unsigned long long)e.first,e.seen,e.changes,e.absent,e.forced,e.native,e.scaled,e.other);
    }
    const vka_img *z=im[8];
    if (z && !lv[8] && vk29_main(z->d.width,z->d.height)) {
        for (int i=0;i<8;i++) {
            const vka_img *a=im[i];
            if (a && !lv[i] && a->d.width==z->d.width && a->d.height==z->d.height &&
                a->w==z->w && a->h==z->h) {
                vk29_add(&trace.samples,0,z->d.width,z->w,z->h,forced);
                break;
            }
        }
        return;
    }
    for (int i=0;i<8;i++) {
        const vka_img *a=im[i];
        if (!a || lv[i] || a->layers!=2 || a->levels!=1 ||
            a->f.vk!=VK_FORMAT_B10G11R11_UFLOAT_PACK32) continue;
        unsigned w=a->d.width, h=a->d.height;
        if (w>=640 && w<=800 && w%40==0 && h==w*9/16) {
            vk29_add(&trace.samples,1,w*2,a->w,a->h,forced);
            break;
        }
    }
}
