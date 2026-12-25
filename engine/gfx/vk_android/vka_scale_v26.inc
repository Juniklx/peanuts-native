// FG-V26: inspect one nearby replay frame when the gamepad requests an FG dump.
// Only the request flag crosses threads. Do not create views or read back pixels.
#include "vka_scale_v26.h"
#include <stdatomic.h>
static _Atomic int rs26_request;
static rs26_buffer rs26;
static unsigned rs26_id;
void vka_scale_request26(void);
void vka_scale_request26(void) { atomic_store_explicit(&rs26_request, 1, memory_order_relaxed); }
uint64_t vka_frame(void);
int vka_scale_meta26(int id, const vka_img *target, char *out, size_t cap);

static void rs26_finish(void) {
    char path[1200], tmp[1210];
    const char *ctl = getenv("DM_CTL"), *slash = ctl ? strrchr(ctl, '/') : NULL;
    int len = slash && slash > ctl && slash - ctl < 1024 ?
        snprintf(path, sizeof path, "%.*s/lsfg-manual-%llu-%u-scale-v26.tsv",
                 (int)(slash - ctl), ctl, (unsigned long long)time(NULL), ++rs26_id) : -1;
    int ok = 0;
    if (len > 0 && (size_t)len < sizeof path) {
        snprintf(tmp, sizeof tmp, "%s.part", path);
        FILE *fp = fopen(tmp, "wb");
        if (fp) {
            ok = fwrite(rs26.data, 1, rs26.used, fp) == rs26.used &&
                 fprintf(fp, "# end passes=%u forced=%u inputs=%u truncated=%d\n",
                         rs26.passes, rs26.forced, rs26.inputs, rs26.clipped) > 0;
            if (fclose(fp) != 0) ok = 0;
            if (!ok || rename(tmp, path) != 0) { remove(tmp); ok = 0; }
        }
    }
    VLOG("FG-V26 scale: replay frame %llu passes=%u forced=%u inputs=%u truncated=%d %s",
         (unsigned long long)rs26.frame, rs26.passes, rs26.forced, rs26.inputs,
         rs26.clipped, ok ? path : "write failed");
    free(rs26.data);
    rs26 = (rs26_buffer){0};
}
static void rs26_pass(vka_img *const *im, const uint32_t *lv, int forced) {
    if (!rs26.phase && !atomic_load_explicit(&rs26_request, memory_order_relaxed)) return;
    int arm = !rs26.phase && atomic_exchange_explicit(&rs26_request, 0, memory_order_relaxed);
    if (rs26_tick(&rs26, vka_frame(), arm)) { rs26_finish(); return; }
    if (rs26.phase != RS26_RECORD) return;
    if (!rs26.data) {
        rs26.data = malloc(RS26_LIMIT);
        if (!rs26.data) { rs26 = (rs26_buffer){0}; VLOG("FG-V26 scale: allocation failed"); return; }
        rs26_line(&rs26, "# FG-V26 replay=%llu scale_q=%u nearby_frame=1\n"
                  "pass\toutput\tforced\trole\tslot\tstage\tshader\tcoord\tserial\tguest\timage\tvkfmt\tlevels\tlayers\tflags\tstate\n",
                  (unsigned long long)rs26.frame, (unsigned)vka_rs_q);
    }
    rs26.passes++; rs26.forced += !!forced;
    for (int i = 0; i < 9 && !rs26.clipped; i++) if (im[i]) {
        char meta[288];
        if (vka_scale_meta26(0, im[i], meta, sizeof meta))
            rs26_line(&rs26, "%llu\t%ux%u\t%d\t%s\t%d\t-\t-\tlv%u\t%s\n",
                (unsigned long long)vka_n_rp, R.full_w, R.full_h, forced,
                i == 8 ? "depth" : "color", i, lv[i], meta);
    }
}
static void rs26_input(int st, const vka_shader *sh, const vka_res *r) {
    if (rs26.clipped || r->tid <= 0 || (r->what != VKA_R_TEX && r->what != VKA_R_IMG)) return;
    char meta[288];
    if (!vka_scale_meta26(r->tid, NULL, meta, sizeof meta)) return;
    int pixel = sh->rs_fetch && vkrs_fb_has(&sh->rs_fb, r->binding);
    int active = R.on && st != 5;
    rs26_line(&rs26, "%llu\t%ux%u\t-\t%s\t%u.%u\t%d\t%016llx\t%s\t%s\n",
        (unsigned long long)vka_n_rp, active ? R.full_w : 0u, active ? R.full_h : 0u,
        r->what == VKA_R_IMG ? "image" : "sample", (unsigned)r->binding, (unsigned)r->elem,
        st, (unsigned long long)sh->key, pixel ? "helper" : "other", meta);
    rs26.inputs++;
}
