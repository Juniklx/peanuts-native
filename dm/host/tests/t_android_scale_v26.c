// Exercise the production trace including its file lifecycle, without Vulkan.
#define _POSIX_C_SOURCE 200809L
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <time.h>
#include <dirent.h>
#include <unistd.h>
#include <sys/stat.h>
#define VLOG(...) ((void)0)
typedef struct { int placeholder; } vka_img;
typedef struct { int tid, what; unsigned binding, elem; } vka_res;
typedef struct { int rs_fetch, rs_fb; uint64_t key; } vka_shader;
enum {VKA_R_IMG=1, VKA_R_TEX=2};
static int vkrs_fb_has(const int *yes, unsigned slot) { return *yes && slot==4; }
static struct { int on; unsigned full_w,full_h; } R = {1,3200,1800};
static uint64_t frame=10,vka_n_rp=55;
static uint32_t vka_rs_q=8;
uint64_t vka_frame(void) { return frame; }
#include "../../gfx/vk_android/vka_scale_v26.inc"
int vka_scale_meta26(int id, const vka_img *target, char *out, size_t cap) {
    if (!target && id != 9) return 0;
    snprintf(out,cap,"42\t1600x900\t3200x1800\t37\t1\t1\t0x8\tscaled"); return 1;
}
int main(void) {
    char dir[]="/tmp/rs26-XXXXXX", path[512], row[1024]; assert(mkdtemp(dir));
    snprintf(path,sizeof path,"%s/ctl.txt",dir); assert(!setenv("DM_CTL",path,1));
    vka_img im={0}, *a[9]={&im, [8]=&im}; uint32_t lv[9]={0};
    rs26_pass(a,lv,0); assert(!rs26.data && !rs26.phase);
    vka_scale_request26(); vka_scale_request26();
    rs26_pass(a,lv,0); rs26_pass(a,lv,0); assert(!rs26.data && rs26.phase==RS26_WAIT);
    frame++; rs26_pass(a,lv,1); assert(rs26.data && rs26.passes==1);
    vka_shader sh={1,1,0x123}; vka_res rec={9,VKA_R_TEX,4,0};
    rs26_input(1,&sh,&rec); rec.tid=0; rs26_input(1,&sh,&rec);
    assert(rs26.inputs==1 && strstr(rs26.data,"helper") && strstr(rs26.data,"depth"));
    vka_n_rp++; rs26_pass(a,lv,0); assert(rs26.passes==2 && rs26.forced==1);
    frame++; rs26_pass(a,lv,0); assert(!rs26.data && !rs26.phase);
    DIR *d=opendir(dir); assert(d); struct dirent *e; int found=0;
    while((e=readdir(d))) if(e->d_name[0]!='.') {
        assert(strstr(e->d_name,"-scale-v26.tsv") && !strstr(e->d_name,".part"));
        snprintf(path,sizeof path,"%s/%s",dir,e->d_name);
        FILE *f=fopen(path,"r"); assert(f); int n=0;
        while(fgets(row,sizeof row,f)) {
            if(row[0]=='#') { if(strstr(row,"passes=2 forced=1 inputs=1 truncated=0")) found++; continue; }
            int tabs=0; for(char *p=row;*p;p++) if(*p=='\t') tabs++;
            assert(tabs==15); n++;
        }
        assert(n==6); fclose(f); assert(!remove(path));
    }
    closedir(d); assert(found==1 && !rmdir(dir));
    rs26_buffer test={.data=malloc(RS26_LIMIT),.used=RS26_LIMIT-4}; assert(test.data);
    rs26_line(&test,"too long\n"); assert(test.clipped && test.used==RS26_LIMIT-4); free(test.data);
    unsetenv("DM_CTL"); vka_scale_request26(); rs26_pass(a,lv,0);
    frame++; rs26_pass(a,lv,0); frame++; rs26_pass(a,lv,0); assert(!rs26.data && !rs26.phase);
    puts("FG-V26 pass timing, frame boundaries, bindings, limits and file checks passed");
}
