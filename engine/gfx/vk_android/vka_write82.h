#ifndef VKA_WRITE82_H
#define VKA_WRITE82_H

int vka_write82_begin(int previous, unsigned total, unsigned hits);

// Only g_w.w slots. All producers initialize a single write without extensions.
// On success stage_writes always replaces the active pointer and payload.
// A type change must clear the other pointers (push_same examines them).
static inline int write82_prepare(VkWriteDescriptorSet *w, uint32_t binding, uint32_t elem,
                                  VkDescriptorType type, int reuse) {
    if (reuse && w->descriptorCount == 1 && w->descriptorType == type &&
        w->dstBinding == binding && w->dstArrayElement == elem && !w->dstSet)
        return 1;
    *w = (VkWriteDescriptorSet){VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstBinding = binding,
        .dstArrayElement = elem, .descriptorCount = 1, .descriptorType = type};
    return 0;
}
#endif
