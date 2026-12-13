// Optional Android 13+ frame timeline on the native presentation thread.
// Resolve newer functions at runtime for older devices. No blocking poll,
// UI-thread work, or callbacks retaining swapchain objects.
#pragma once
#include <android/choreographer.h>
#include <android/looper.h>
#include <dlfcn.h>
#include "vka_clock_v24.h"

typedef struct {
    AChoreographer *ch;
    void (*post)(AChoreographer *, AChoreographer_vsyncCallback, void *);
    size_t (*length)(const AChoreographerFrameCallbackData *);
    size_t (*preferred)(const AChoreographerFrameCallbackData *);
    int64_t (*expected)(const AChoreographerFrameCallbackData *, size_t);
    int tried, pending;
    uint64_t prediction, generation, requested;
} android_clock24;

static android_clock24 g_android24;
static void vk24_android_reset(void) {
    g_android24.generation++;
    g_android24.prediction = 0;
}
static void vk24_vsync(const AChoreographerFrameCallbackData *data, void *user) {
    android_clock24 *a = user;
    a->pending = 0;
    if (!data || a->generation != a->requested) return;
    size_t n = a->length(data);
    if (!n) return;
    size_t i = a->preferred(data);
    if (i >= n) return;
    int64_t t = a->expected(data, i);
    if (t > 0) a->prediction = (uint64_t)t;
}
static uint64_t vk24_android_poll(int active) {
    android_clock24 *a = &g_android24;
    if (!active && !a->pending) return 0;
    if (!a->tried) {
        a->tried = 1;
        a->post = (void *)dlsym(RTLD_DEFAULT, "AChoreographer_postVsyncCallback");
        a->length = (void *)dlsym(RTLD_DEFAULT, "AChoreographerFrameCallbackData_getFrameTimelinesLength");
        a->preferred = (void *)dlsym(RTLD_DEFAULT, "AChoreographerFrameCallbackData_getPreferredFrameTimelineIndex");
        a->expected = (void *)dlsym(RTLD_DEFAULT, "AChoreographerFrameCallbackData_getFrameTimelineExpectedPresentationTimeNanos");
        if (a->post && a->length && a->preferred && a->expected &&
            !ALooper_forThread() && ALooper_prepare(ALOOPER_PREPARE_ALLOW_NON_CALLBACKS))
            a->ch = AChoreographer_getInstance();
    }
    if (!a->ch) return 0;
    if (a->pending) (void)ALooper_pollOnce(0, NULL, NULL, NULL);
    if (active && !a->pending) {
        a->pending = 1;
        a->requested = a->generation;
        a->post(a->ch, vk24_vsync, a);
    }
    return active ? a->prediction : 0;
}
