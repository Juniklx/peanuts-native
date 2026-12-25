// Included in vka_imgmem.c. All pool and stats accesses use g_imu.
// Only plain allocations without a dedicated image, flags or pNext are recycled.
#include "vka_reuse28.h"
#include <time.h>
#include <stdio.h>
static vk28_pool idle28;
static struct { uint64_t hits[2], misses[2], hit_ns, miss_ns, released, report; } rt28;
static uint64_t tick28(void) {
    struct timespec t;
    if (clock_gettime(CLOCK_MONOTONIC, &t)) return 0;
    return (uint64_t)t.tv_sec * 1000000000ull + (uint64_t)t.tv_nsec;
}
void vka_imem28_tick(uint64_t frame, int enabled, int pressure, uint64_t limit, uint64_t total) {
    uint64_t old[VK28_N];
    pthread_mutex_lock(&g_imu);
    uint64_t active = total > idle28.bytes ? total - idle28.bytes : 0;
    uint64_t available = limit > active ? limit - active : 0;
    uint64_t cap = enabled && !pressure && available > VK28_CAP ? available - VK28_CAP : 0;
    int n = vk28_trim(&idle28,frame,cap,old);
    rt28.released += n;
    char report[320] = {0};
    if (enabled && frame - rt28.report >= 300) {
        rt28.report = frame;
        snprintf(report,sizeof report,"FG-V28 reuse: frame %llu base hit/miss %llu/%llu scaled %llu/%llu bind_ms hit %.2f miss %.2f idle %d %.1f MiB cap %.1f released %llu",
                 (unsigned long long)frame,(unsigned long long)rt28.hits[0],(unsigned long long)rt28.misses[0],
                 (unsigned long long)rt28.hits[1],(unsigned long long)rt28.misses[1],
                 rt28.hit_ns / 1e6,rt28.miss_ns / 1e6,idle28.n,idle28.bytes / 1048576.0,
                 idle28.limit / 1048576.0,(unsigned long long)rt28.released);
    }
    pthread_mutex_unlock(&g_imu);
    for (int i=0;i<n;i++) vk.vkFreeMemory(V.dev,(VkDeviceMemory)(uintptr_t)old[i],NULL);
    if (report[0]) VLOG("%s", report);
}
static void drain28(void) {
    uint64_t old[VK28_N];
    pthread_mutex_lock(&g_imu);
    int n=vk28_trim(&idle28,idle28.frame,0,old);
    rt28.released += n;
    pthread_mutex_unlock(&g_imu);
    for (int i=0;i<n;i++) vk.vkFreeMemory(V.dev,(VkDeviceMemory)(uintptr_t)old[i],NULL);
}
static int keep28(const vka_imem *m) { // under g_imu, after the final image has been destroyed
    return m->rt28type && vk28_put(&idle28,(uint64_t)(uintptr_t)m->dm,m->rt28type-1,m->size);
}
static VkResult plain28(VkImage img, uint32_t type, const VkMemoryRequirements *mr,
                        int scaled, VkDeviceMemory *out) {
    uint64_t start=tick28();
    pthread_mutex_lock(&g_imu);
    uint64_t h=vk28_take(&idle28,type,mr->size);
    pthread_mutex_unlock(&g_imu);
    VkDeviceMemory dm=(VkDeviceMemory)(uintptr_t)h;
    VkResult r=VK_SUCCESS;
    if (!h) {
        VkMemoryAllocateInfo ai={VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,.allocationSize=mr->size,.memoryTypeIndex=type};
        r=vk.vkAllocateMemory(V.dev,&ai,NULL,&dm);
        if (r) { drain28(); return r; }
    }
    r=vk.vkBindImageMemory(V.dev,img,dm,0);
    if (r) { vk.vkFreeMemory(V.dev,dm,NULL); return r; }
    uint64_t elapsed=tick28()-start;
    pthread_mutex_lock(&g_imu);
    if (h) { rt28.hits[scaled]++; rt28.hit_ns+=elapsed; }
    else { rt28.misses[scaled]++; rt28.miss_ns+=elapsed; }
    pthread_mutex_unlock(&g_imu);
    *out=dm;
    return VK_SUCCESS;
}
VkResult vka_imem_bind_rt28(VkImage img, uint32_t type, const VkMemoryRequirements *mr, vka_imem *m) {
    if (vk.vkGetImageMemoryRequirements2 && type < VK_MAX_MEMORY_TYPES) {
        VkMemoryDedicatedRequirements dr={VK_STRUCTURE_TYPE_MEMORY_DEDICATED_REQUIREMENTS};
        VkMemoryRequirements2 r2={VK_STRUCTURE_TYPE_MEMORY_REQUIREMENTS_2,&dr};
        VkImageMemoryRequirementsInfo2 ri={VK_STRUCTURE_TYPE_IMAGE_MEMORY_REQUIREMENTS_INFO_2,NULL,img};
        vk.vkGetImageMemoryRequirements2(V.dev,&ri,&r2);
        if (!dr.requiresDedicatedAllocation && !dr.prefersDedicatedAllocation) {
            memset(m,0,sizeof *m);
            if (!plain28(img,type,mr,1,&m->dm)) {
                m->size=mr->size; m->rt28type=type+1;
                pthread_mutex_lock(&g_imu); S.ded++; S.ded_bytes+=mr->size; pthread_mutex_unlock(&g_imu);
                return VK_SUCCESS;
            }
        }
    }
    return vka_imem_bind(img,type,mr,m);
}
