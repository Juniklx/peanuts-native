// Replay synthetic pass openings against the production observer.
#include "../../gfx/vk_android/vka_resscale.h"
#include "../../gfx/vk_android/vka_botw_half_v27.h"
#include "../../gfx/vk_android/vka_reuse28.h"
#include <stdio.h>
#include <assert.h>
typedef struct {
    struct { unsigned width,height; } d;
    struct { unsigned vk; } f;
    unsigned w,h,layers,levels;
} vka_img;
enum { VK_FORMAT_B10G11R11_UFLOAT_PACK32=122 };
static uint64_t frame;
static unsigned vka_rs_q=5;
static int enabled=1, lines;
static char last[400];
static uint64_t vka_frame(void) { return frame; }
#define VKA_ENV(k,d) enabled
#define VLOG(...) do { lines++; snprintf(last,sizeof last,__VA_ARGS__); } while (0)
#include "../../gfx/vk_android/vka_drs29.inc"

int main(void) {
    for (unsigned q=2;q<=9;q++) {
        int allow=q==5 || q==6 || q==8;
        assert(vk29_scale(q)==allow && vk27_enabled("1",q)==allow);
        for (unsigned w=1280;w<=1600;w+=80) {
            assert(vk28_target(q,w,w*9/16,6u<<20)==allow);
            assert(vk27_array(allow,1,w/2,w*9/32,2,1,0,8)==allow);
            assert(vk27_array(allow,1,w/2,w*9/32,1,0,1,0)==allow);
        }
    }
    assert(vkrs_parse("1.25")==5 && vkrs_dim(1600,5)==2000 && vkrs_dim(900,5)==1125);
    assert(vkrs_dim(800,5)==1000 && vkrs_dim(450,5)==562);
    vka_img a={{1600,900},{37},2000,1125,1,1}, z=a, b={{800,450},{122},1000,562,2,1};
    vka_img *main[9]={[0]=&a,[8]=&z}, *half[9]={[0]=&b,[1]=&b};
    uint32_t lv[9]={0};
    drs29_pass(half,lv,0);drs29_pass(main,lv,0);assert(!lines);
    frame=1;drs29_pass(main,lv,0);
    assert(lines==1 && strstr(last,"frame 0 q=5 guest=1600x900 scene=2000x1125 half=1000x562"));
    frame=2; drs29_pass(main,lv,0);
    assert(lines==2 && strstr(last,"half=0x0"));
    b.w=800;b.h=450;drs29_pass(half,lv,1);
    frame=3;drs29_pass(main,lv,0);
    assert(lines==3 && strstr(last,"half=800x450") && strstr(last,"forced=1"));
    for(frame=4;frame<=30;frame++) {
        a=z=(frame%2) ? (vka_img){{1600,900},{37},2000,1125,1,1}
                      : (vka_img){{1280,720},{37},1600,900,1,1};
        drs29_pass(main,lv,0);
    }
    assert(lines==5 && strstr(last,"window frame 29") && strstr(last,"measured=30 changes=26"));
    enabled=0;drs29_pass(main,lv,0);assert(lines==5);
    enabled=1;frame=42;drs29_pass(half,lv,0);drs29_pass(main,lv,0);
    frame=43;drs29_pass(main,lv,0);
    assert(lines==6 && strstr(last,"guest=1280x720 scene=1600x900 half=0x0"));
    vk29_samples x={0};
    vk29_add(&x,0,1360,1700,956,0);vk29_add(&x,0,1440,1800,1012,0);
    vk29_add(&x,0,1440,1800,1012,0);vk29_add(&x,1,1360,850,477,0);
    assert(vk29_select(&x).guest==1440 && vk29_select(&x).hw==0);
    puts("FG-V29 scale, real target dimensions, frame rollover and bounded DRS logging passed");
}
