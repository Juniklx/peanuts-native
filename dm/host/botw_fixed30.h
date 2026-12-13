// FG-V30. Let the two Peanuts render-scale stubs accept exact 1.0 as a
// fixed factor. Only the host-generated area of the in-memory pack changes.
#ifndef BOTW_FIXED30_H
#define BOTW_FIXED30_H
#include "../gfx/vk_android/vka_resscale.h"

#define BOTW30_BUILD "cd57b23fa4bbad65803d9788c01821ee"
static inline int botw30_requested(const char *module, const char *build, const char *flag, const char *scale) {
    if (!flag || strcmp(flag,"1") || strcmp(module,"main") || strcmp(build,BOTW30_BUILD)) return 0;
    uint32_t q = vkrs_parse(scale);
    return q == 5 || q == 6 || q == 8;
}

// Branch sources are already bounds checked. Return an invalid offset for
// anything other than B (also rejects BL, conditional and indirect branches).
static inline int64_t botw30_target(const uint8_t *base, size_t pc) {
    uint32_t w;
    memcpy(&w,base+pc,4);
    if ((w & 0xfc000000u) != 0x14000000u) return -1;
    int64_t imm = w & 0x03ffffffu;
    if (imm >= 0x02000000) imm -= 0x04000000;
    return (int64_t)pc + imm*4;
}

static inline uint32_t botw30_state_page(size_t pc, size_t state) {
    uint32_t d = (uint32_t)((state >> 12) - (pc >> 12)) & 0x1fffffu;
    return 0x90000008u | ((d & 3u) << 29) | ((d >> 2) << 5); // ADRP x8,state
}

// Return the start of the verified pair, or zero without any write.
// The two entry sites are read only. Check the complete generated sequence
// against dm/games/01007EF00011E000/patches.tsv, including the state page
// references and all the exits, before removing either 1.0 exception.
static inline size_t botw30_fix(uint8_t *base, size_t size, size_t text_end, size_t patch, size_t state) {
    enum { APPLY = 0x1266880, TICK = 0x126686c, END = 0x1266950, LEN = 17*4 };
    if (!base || size > UINT32_MAX || text_end < END+4 || patch < text_end || patch > size ||
        (patch & 3) || state < text_end || (state & 4095) || state > patch-0x40) return 0;
    int64_t dest = botw30_target(base,APPLY);
    if (dest < (int64_t)patch || dest > (int64_t)size-LEN || botw30_target(base,TICK) != dest+40) return 0;
    size_t pos = (size_t)dest;
    const uint32_t apply[] = {botw30_state_page(pos,state),0xbd401100,0x1e202008,0x540000ad,
        0x1e2e1001,0x1e212000,0x54000040,0x1e204008,0xf940ae88};
    const uint32_t tick[] = {botw30_state_page(pos+40,state),0xb9401108,0x34000088,0x52091908,0x34000048};
    if (memcmp(base+pos,apply,sizeof apply) || memcmp(base+pos+40,tick,sizeof tick) ||
        botw30_target(base,pos+36) != APPLY+4 || botw30_target(base,pos+60) != APPLY ||
        botw30_target(base,pos+64) != END) return 0;
    const uint32_t nop = 0xd503201f;
    memcpy(base+pos+24,&nop,4); // use the state value also at 1.0
    memcpy(base+pos+56,&nop,4); // reapply each frame also at 1.0
    return pos;
}
#endif
