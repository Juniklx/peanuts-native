package dev.peanuts.app;

import java.util.List;

/** Shared Vulkan defaults. Leave frame rate, resolution and game shaders to each profile. */
final class Fg45Defaults {
    private Fg45Defaults() {}
    private static final String[] DEFAULTS = {
        "DM_VK_STAGE_FAST=1", "DM_VK_PSO_KEY_FAST=1", "DM_VK_PSO_RECENT=4",
        "DM_VK_POOL_BIND_MEMO=1", "DM_VK_GIVEBACK_SMALL=1", "DM_VK_PRUNE_MS=3",
        "DM_LSFG_INPUT_COPY=1", "DM_LSFG_SKIP_UNUSED_BETA=1",
        "DM_VK_SHARED_FILTER_LOG=1",
        // V104. Retain the game's chunk thresholds and driver settings.
        "DM_VK_ENC_SINGLE_V73=1", "DM_VK_PACK_V99=1",
        "DM_VK_IMAGE_WALK_V75=1", "DM_VK_IMAGE_RUN_V103=1",
        // Direct spans and deferred shadows use the fast uniform-buffer path.
        "DM_VK_STAGE_HOT_V105=1", "DM_VK_UBO_DIRECT_V74=1",
        "DM_VK_UBO_SPAN_V83=1", "DM_VK_UB_SHADOW_V96=1",
        "DM_VK_SUPPORT_V93=1", "DM_VK_CHUNK_BALANCE_V76=1"
    };

    static boolean eligible(String id) {
        return id != null && id.matches("[a-fA-F0-9]{16}") && !BotwDefaults.applies(id);
    }

    static void add(String id, boolean enabled, List<String> env) {
        if (!enabled || !eligible(id)) return;
        if ("010073401175E000".equalsIgnoreCase(id) &&
                env.stream().noneMatch(s -> s.startsWith("DM_VK_CRASH_RECOVER_V46=")))
            env.add("DM_VK_CRASH_RECOVER_V46=1");
        defaults: for (String line : DEFAULTS) {
            String key = line.substring(0, line.indexOf('=') + 1);
            for (String set : env) if (set.startsWith(key)) continue defaults;
            env.add(line);
        }
    }
}
