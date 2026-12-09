// FG-V11: pure schedule for independent same-level gamma/delta branches.
// Each step requires a compute barrier before its dispatch(es).
#pragma once
typedef struct { int gamma, delta; } lsfg_fine_step;
static inline unsigned lsfg_fine_steps(int paired) { return paired ? 10u : 15u; }
static inline lsfg_fine_step lsfg_fine_at(int paired, unsigned step) {
    if (paired) return (lsfg_fine_step){step < 5 ? (int)step : -1, (int)step};
    return step < 5 ? (lsfg_fine_step){(int)step,-1} : (lsfg_fine_step){-1,(int)step-5};
}

// Only later fine levels have identical seed constants and preceding gamma.
// Stage 1 must run before gamma stage 2 overwrites its seed.
static inline int lsfg_share_seed(int enabled, int paired, int same_seed_inputs) {
    return enabled && paired && same_seed_inputs;
}
