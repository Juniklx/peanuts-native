package dev.peanuts.app;
import java.io.File;
import java.nio.file.Files;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.List;
public final class BotwDefaultsTest {
    static void check(boolean ok){if(!ok)throw new AssertionError();}
    static HashMap<String,String> map(List<String> lines){
        HashMap<String,String> m=new HashMap<>();
        for(String line:lines){int i=line.indexOf('=');m.put(line.substring(0,i),line.substring(i+1));}
        return m;
    }
    public static void main(String[] args)throws Exception{
        ArrayList<String> env=new ArrayList<>();
        BotwDefaults.add("other",env);check(env.isEmpty());
        BotwDefaults.add("01007ef00011e000",env);
        HashMap<String,String> m=map(env);
        check(m.size()==env.size());
        check("1".equals(m.get("DM_VK_ENC_SINGLE_V73")));
        check("1".equals(m.get("DM_VK_RING_CREDIT_V106")));
        check("1".equals(m.get("DM_VK_BATCH_AB_V107")));
        check(!m.containsKey("DM_VK_ENC_BATCH"));
        check("1".equals(m.get("DM_VK_UBO_DIRECT_V74")));
        check("1".equals(m.get("DM_VK_IMAGE_WALK_V75")));
        check("1".equals(m.get("DM_VK_CHUNK_BALANCE_V76")));
        check("1".equals(m.get("DM_VK_UBO_SPAN_V83")));
        check("1".equals(m.get("DM_VK_UB_SHADOW_V96")));
        check("0".equals(m.get("DM_VK_CB_GAPS_V100")));
        check("0".equals(m.get("DM_VK_PUSH_PLAN_V101")));
        check("1".equals(m.get("DM_VK_BIND_PLAN_V102")));
        check("1".equals(m.get("DM_VK_FUSE_INDEX_V105")));
        check("1".equals(m.get("DM_VK_IMAGE_RUN_V103")));
        check("1".equals(m.get("DM_VK_PACK_V99")));
        check("1".equals(m.get("DM_VK_DIAG_V98")));
        check("1".equals(m.get("DM_VK_CB_REACH_V97")));
        check("1000".equals(m.get("DM_VK_UB_STATS")));
        check(!m.containsKey("DM_VK_SNAPSHOT_COLOR_V94"));
        check("2".equals(m.get("DM_VK_RGB_V92")));
        check("1".equals(m.get("DM_VK_SUPPORT_V93")));
        check(!m.containsKey("DM_VK_READ_V91"));
        check("1".equals(m.get("DM_VK_HOT_V88")) && "1".equals(m.get("DM_VK_FOCUS_V89")));
        check(!m.containsKey("DM_VK_TAIL_AB_V90"));
        check(!m.containsKey("DM_VK_FEEDBACK_AB_V85"));
        check(!m.containsKey("DM_VK_OVERLAP_AB_V86"));
        check(!m.containsKey("DM_VK_BATCH_AB_V87"));
        check(!m.containsKey("DM_VK_RETRY_AB_V84"));
        check(!m.containsKey("DM_VK_UBO_AB_V83"));
        check(!m.containsKey("DM_VK_SWEEP_V80"));
        check(!m.containsKey("DM_VK_GROUND_AB_V81"));
        check(!m.containsKey("DM_VK_WRITE_AB_V82"));
        check("1".equals(m.get("DM_VK_INSTANCE_VS_V78")));
        check("1".equals(m.get("DM_VK_GROUND_BATCH_V79")));
        check(!m.containsKey("DM_VK_INSTANCE") && !m.containsKey("DM_VK_DIAG_V77"));
        check(!m.containsKey("DM_VK_GPUPROF") && !m.containsKey("DM_VK_SHADER_STATS"));
        check("125".equals(m.get("DM_VK_CHUNK")) && "125".equals(m.get("DM_VK_CHUNK_PASS")));
        check("0".equals(m.get("DM_VK_FG_IMG_TRACE")));
        check("1000".equals(m.get("DM_VK_PACE_LOG")));
        // Push deltas follow the driver's default. Mode and quality stay user-controlled.
        check(!m.containsKey("DM_VK_PUSH_DELTA") && !m.containsKey("DM_OPMODE"));
        for (String key : new String[]{"DM_VK_ENC_SINGLE_V73","DM_VK_RING_CREDIT_V106","DM_VK_BATCH_AB_V107","DM_VK_UBO_DIRECT_V74","DM_VK_IMAGE_WALK_V75","DM_VK_CHUNK_BALANCE_V76","DM_VK_INSTANCE_VS_V78","DM_VK_GROUND_BATCH_V79","DM_VK_UBO_SPAN_V83","DM_VK_UB_SHADOW_V96","DM_VK_CB_REACH_V97","DM_VK_DIAG_V98","DM_VK_PACK_V99","DM_VK_IMAGE_RUN_V103","DM_VK_FUSE_INDEX_V105","DM_VK_UB_STATS","DM_VK_RGB_V92","DM_VK_SUPPORT_V93","DM_VK_HOT_V88","DM_VK_FOCUS_V89","DM_VK_PACE_LOG"}) {
            env.add(key+"=0");
            check("0".equals(map(env).get(key)));
        }
        env.add("DM_VK_BIND_PLAN_V102=0");
        check("0".equals(map(env).get("DM_VK_BIND_PLAN_V102")));
        env.add("DM_VK_PUSH_PLAN_V101=1");
        check("1".equals(map(env).get("DM_VK_PUSH_PLAN_V101")));
        env.add("DM_VK_CB_GAPS_V100=2");
        check("2".equals(map(env).get("DM_VK_CB_GAPS_V100")));
        env.add("DM_VK_FG_IMG_TRACE=1");
        check("1".equals(map(env).get("DM_VK_FG_IMG_TRACE")));
        for(String key:new String[]{"DM_VK_BOTW_RECOVER_V31","DM_BOTW_FIXED_V30","DM_VK_BOTW_TRACE_V29","DM_VK_BOTW_REUSE_V28","DM_VK_BOTW_HALF_V27","DM_VK_FG_CLOCK_V24","DM_VK_POOL_BIND_MEMO","DM_VK_WALK_SIMPLE","DM_VK_STAGE_FAST","DM_VK_STAGE_HOT_V105","DM_VK_DRAW_ENV_SNAPSHOT","DM_VK_PSO_KEY_FAST","DM_VK_UI_FIX_V89","DM_VK_BC4_R8_V95","DM_VK_UI_ATLAS_2X_V96","DM_VK_UI_ATLAS_SECONDARY_V100","DM_LSFG_INPUT_COPY","DM_LSFG_PAIR_BARRIERS","DM_LSFG_REUSE_MOTION_SEED","DM_LSFG_SKIP_UNUSED_BETA"})
            check("1".equals(m.get(key)));
        for(String key:new String[]{"DM_LSFG_OCCLUSION","DM_LSFG_CAPTURE_PAD","DM_LSFG_OCCLUSION_AB","DM_LSFG_ADAPTIVE_60","DM_LSFG_GENERATE_BARRIER"})
            check("0".equals(m.get(key)));
        for(String key:new String[]{"DM_LSFG","DM_LSFG_MULT","DM_LSFG_FLOW","DM_LSFG_TARGET","DM_FPS_LIMIT","DM_RENDER_SCALE","DM_RES_SCALE","DM_PRESENT_HZ","DM_VSYNC_HZ"})
            check(!m.containsKey(key));
        check("4".equals(m.get("DM_VK_PSO_RECENT")));
        env.add("DM_VK_POOL_BIND_MEMO=0");env.add("DM_VK_WALK_SIMPLE=0");
        check("0".equals(map(env).get("DM_VK_POOL_BIND_MEMO")) && "0".equals(map(env).get("DM_VK_WALK_SIMPLE")));
        env.add("DM_VK_PSO_KEY_FAST=0");env.add("DM_VK_PSO_RECENT=1");
        check("0".equals(map(env).get("DM_VK_PSO_KEY_FAST")) && "1".equals(map(env).get("DM_VK_PSO_RECENT")));
        env.add("DM_VK_UI_FIX_V89=0");check("0".equals(map(env).get("DM_VK_UI_FIX_V89")));
        env.add("DM_VK_BOTW_HALF_V27=0");check("0".equals(map(env).get("DM_VK_BOTW_HALF_V27")));
        env.add("DM_VK_BOTW_REUSE_V28=0");check("0".equals(map(env).get("DM_VK_BOTW_REUSE_V28")));
        check("1".equals(m.get("DM_VK_BOTW_HALF_V27")));
        env.add("DM_VK_BOTW_TRACE_V29=0");check("0".equals(map(env).get("DM_VK_BOTW_TRACE_V29")));
        env.add("DM_BOTW_FIXED_V30=0");check("0".equals(map(env).get("DM_BOTW_FIXED_V30")));
        env.add("DM_VK_BOTW_RECOVER_V31=0");check("0".equals(map(env).get("DM_VK_BOTW_RECOVER_V31")));
        check("3".equals(m.get("DM_VK_BOTW_TERRAIN_V32")));
        env.add("DM_VK_BOTW_TERRAIN_V32=0");check("0".equals(map(env).get("DM_VK_BOTW_TERRAIN_V32")));
        check("3".equals(m.get("DM_VK_BOTW_TERRAIN_V33")));
        env.add("DM_VK_BOTW_TERRAIN_V33=0");check("0".equals(map(env).get("DM_VK_BOTW_TERRAIN_V33")));
        check("1".equals(m.get("DM_VK_BOTW_LIGHT_V34")));
        check("7".equals(m.get("DM_VK_BOTW_SHRINE_V36")));
        check("7".equals(m.get("DM_VK_BOTW_GROUND_V37")));
        check("1".equals(m.get("DM_VK_BOTW_RAIN_V38")));
        check("2".equals(m.get("DM_VK_BOTW_UI_V39")));
        check("1".equals(m.get("DM_VK_BOTW_UI_V40")));
        check("3".equals(m.get("DM_VK_BOTW_UI_V43")));
        env.add("DM_VK_BOTW_UI_V39=0");check("0".equals(map(env).get("DM_VK_BOTW_UI_V39")));
        env.add("DM_VK_BOTW_UI_V40=0");check("0".equals(map(env).get("DM_VK_BOTW_UI_V40")));
        env.add("DM_VK_BOTW_UI_V43=0");check("0".equals(map(env).get("DM_VK_BOTW_UI_V43")));
        env.add("DM_VK_BOTW_RAIN_V38=0");check("0".equals(map(env).get("DM_VK_BOTW_RAIN_V38")));
        env.add("DM_VK_BOTW_GROUND_V37=0");check("0".equals(map(env).get("DM_VK_BOTW_GROUND_V37")));
        env.add("DM_VK_BOTW_SHRINE_V36=0");check("0".equals(map(env).get("DM_VK_BOTW_SHRINE_V36")));
        env.add("DM_VK_BOTW_LIGHT_V34=0");check("0".equals(map(env).get("DM_VK_BOTW_LIGHT_V34")));
        File dir=Files.createTempDirectory("botw-defaults").toFile();
        try{
            env.clear();BotwDefaults.firmware("01007EF00011E000",dir,env);check(env.isEmpty());
            File font=new File(dir,"firmware/fonts/standard.ttf");
            check(font.getParentFile().mkdirs());Files.write(font.toPath(),new byte[]{1});
            BotwDefaults.firmware("other",dir,env);check(env.isEmpty());
            BotwDefaults.firmware("01007EF00011E000",dir,env);
            check(env.size()==1 && font.getPath().equals(map(env).get("DM_SHARED_FONT")));
            Files.delete(font.toPath());Files.delete(font.getParentFile().toPath());Files.delete(font.getParentFile().getParentFile().toPath());
        }finally{Files.deleteIfExists(dir.toPath());}
        System.out.println("FG-V29 BOTW defaults, scope, override and optional firmware tests passed");
    }
}
