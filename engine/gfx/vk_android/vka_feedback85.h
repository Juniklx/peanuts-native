#ifndef VKA_FEEDBACK85_H
#define VKA_FEEDBACK85_H
typedef struct {
    unsigned views, combined, hazards, skipped, attached;
} feedback85_counts;
int vka_feedback85_publish(int previous, const feedback85_counts *counts);
void vka_feedback85_begin(void);
#endif
