package dev.peanuts.app;

import java.io.File;
import java.util.List;

/** BOTW tested compatibility/optimization profile. Launcher and explicit user overrides win. */
final class BotwDefaults {
    private static final String TITLE = "01007EF00011E000";
    private static final String[] DEFAULTS = {
        "DM_VK_UI_FIX_V89=1",
        "DM_VK_BC4_R8_V95=1",
        "DM_VK_UI_ATLAS_2X_V96=1",
        "DM_VK_UI_ATLAS_SECONDARY_V100=1",
        "DM_VK_BOTW_UI_V39=2",
        "DM_VK_BOTW_UI_V40=1",
        "DM_VK_BOTW_UI_V43=3",
        "DM_VK_ENC_SINGLE_V73=1",
        "DM_VK_RING_CREDIT_V106=1",
        "DM_VK_BATCH_AB_V107=1",
        "DM_VK_UBO_DIRECT_V74=1",
        "DM_VK_IMAGE_WALK_V75=1",
        // FG-V22 experiment for BOTW. Explicit overrides still win.
        "DM_VK_STAGE_FAST=1",
        "DM_VK_STAGE_HOT_V105=1",
        "DM_VK_DRAW_ENV_SNAPSHOT=1",
        "DM_VK_PSO_KEY_FAST=1",
        "DM_VK_PSO_RECENT=4",
        "DM_VK_POOL_BIND_MEMO=1",
        "DM_VK_WALK_SIMPLE=1",
        "DM_VK_BOTW_TERRAIN_V32=3",
        "DM_VK_BOTW_TERRAIN_V33=3",
        "DM_VK_BOTW_LIGHT_V34=1",
        "DM_VK_BOTW_SHRINE_V36=7",
        "DM_VK_BOTW_GROUND_V37=7",
        "DM_VK_BOTW_RAIN_V38=1",
        "DM_VK_BOTW_RECOVER_V31=1",
        "DM_BOTW_FIXED_V30=1",
        "DM_VK_BOTW_TRACE_V29=1",
        "DM_VK_BOTW_REUSE_V28=1",
        "DM_VK_BOTW_HALF_V27=1",
        "DM_VK_FG_CLOCK_V24=1",
        // Match the one-second BOTW performance logs without tracing each new image.
        "DM_VK_FG_IMG_TRACE=0",
        "DM_VK_PACE_LOG=1000",
        "DM_VK_CHUNK=125",
        "DM_VK_CHUNK_PASS=125",
        "DM_VK_CHUNK_BALANCE_V76=1",
        // Retain direct UBO spans during targeted fragment shader profiling.
        "DM_VK_UBO_SPAN_V83=1",
        "DM_VK_UB_SHADOW_V96=1",
        "DM_VK_CB_GAPS_V100=0",
        "DM_VK_PUSH_PLAN_V101=0",
        "DM_VK_BIND_PLAN_V102=1",
        "DM_VK_FUSE_INDEX_V105=1",
        "DM_VK_IMAGE_RUN_V103=1",
        "DM_VK_PACK_V99=1",
        "DM_VK_DIAG_V98=1",
        "DM_VK_CB_REACH_V97=1",
        "DM_VK_UB_STATS=1000",
        "DM_VK_RGB_V92=2",
        "DM_VK_SUPPORT_V93=1",
        "DM_VK_HOT_V88=1",
        "DM_VK_FOCUS_V89=1",
        // V79 terrain scheduling experiment. Keep the V37 input checks and copies.
        "DM_VK_GROUND_BATCH_V79=1",
        // Retain the V78 fast path. Game settings still control instanced draws.
        "DM_VK_INSTANCE_VS_V78=1",
        "DM_VK_PRUNE_MS=3",
        "DM_VK_GIVEBACK_SMALL=1",
        "DM_LSFG_PAIR_BARRIERS=1",
        "DM_LSFG_SKIP_UNUSED_BETA=1",
        "DM_LSFG_INPUT_COPY=1",
        "DM_LSFG_REUSE_MOTION_SEED=1",
        "DM_LSFG_FAST_RECOVERY=1",
        "DM_LSFG_ADAPT_RECOVERY=1",
        "DM_LSFG_FIXED_GRID_HOLD=1",
        "DM_VK_FG_REFRESH_CAP=1",
        "DM_VK_FG_GRID=1",
        "DM_LSFG_UI_THRESHOLD=50",
        "DM_LSFG_ADAPTIVE_60=0",
        "DM_LSFG_ADAPTIVE_GUARD=0",
        "DM_LSFG_ADAPTIVE_PHASE=0",
        "DM_LSFG_RESAMPLE=0",
        "DM_LSFG_GENERATE_BARRIER=0",
        "DM_LSFG_OCCLUSION=0",
        "DM_LSFG_OCCLUSION_AB=0",
        "DM_LSFG_CAPTURE_PAD=0"
    };
    private BotwDefaults() {}
    static boolean applies(String id) { return TITLE.equalsIgnoreCase(id); }
    static void add(String id, List<String> env) {
        if (!applies(id)) return;
        // Default values only. Insert before launcher settings and user overrides.
        for (String line : DEFAULTS) env.add(line);
    }
    static void firmware(String id, File files, List<String> env) {
        if (!applies(id) || files == null) return;
        path(env, "DM_MII_DB", new File(files,"mii/database.bin"), false);
        path(env, "DM_SHARED_FONT", new File(files,"firmware/fonts/standard.ttf"), false);
        path(env, "DM_SHARED_FONT_EXT", new File(files,"firmware/fonts/nintendo_ext.ttf"), false);
        path(env, "DM_MII_MODEL", new File(files,"firmware/miimodel"), true);
    }
    private static void path(List<String> env, String key, File file, boolean directory) {
        if (directory ? !file.isDirectory() : !file.isFile() || file.length()==0) return;
        // 0.2.1 provides common firmware paths first. Supply only missing BOTW fallbacks.
        for (String line : env) if (line.startsWith(key+"=")) return;
        env.add(key+"="+file.getPath());
    }
}
