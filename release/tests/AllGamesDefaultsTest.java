package dev.peanuts.app;

import java.nio.file.Files;
import java.nio.file.Paths;
import java.util.ArrayList;
import java.util.HashSet;

public final class AllGamesDefaultsTest {
    private static final String[] SHARED_V104 = {
        "DM_VK_ENC_SINGLE_V73", "DM_VK_UBO_DIRECT_V74", "DM_VK_IMAGE_WALK_V75",
        "DM_VK_CHUNK_BALANCE_V76", "DM_VK_UBO_SPAN_V83", "DM_VK_SUPPORT_V93",
        "DM_VK_UB_SHADOW_V96", "DM_VK_PACK_V99", "DM_VK_IMAGE_RUN_V103", "DM_VK_STAGE_HOT_V105"
    };

    public static void main(String[] args) throws Exception {
        HashSet<String> ids = new HashSet<>();
        for (String row : Files.readAllLines(Paths.get(args[0]))) {
            String id = row.trim();
            if (id.isEmpty() || id.startsWith("#")) continue;
            if (!id.matches("[0-9A-F]{16}") || !ids.add(id)) throw new AssertionError(id);
            ArrayList<String> env = new ArrayList<>();
            BotwDefaults.add(id, env);
            ArrayList<String> original = new ArrayList<>(env);
            Fg45Defaults.add(id, false, env);
            if (!env.equals(original)) throw new AssertionError("Opt-out changed " + id);
            Fg45Defaults.add(id, true, env);
            if (BotwDefaults.applies(id)) {
                if (!env.equals(original) || Fg45Defaults.eligible(id.toLowerCase(java.util.Locale.ROOT)))
                    throw new AssertionError("BOTW changed");
            } else {
                boolean crash = id.equals("010073401175E000");
                int expected = (crash ? 10 : 9) + SHARED_V104.length;
                ArrayList<String> overrides = new ArrayList<>();
                for (String key : SHARED_V104) {
                    if (!env.contains(key + "=1")) throw new AssertionError(id + " missing " + key);
                    overrides.add(key + "=0");
                }
                Fg45Defaults.add(id.toLowerCase(java.util.Locale.ROOT), true, overrides);
                Fg45Defaults.add(id, true, overrides);
                if (overrides.size() != expected) throw new AssertionError("Duplicate keys " + id);
                for (String key : SHARED_V104)
                    if (!overrides.contains(key + "=0") || overrides.contains(key + "=1"))
                        throw new AssertionError("Lost override " + id + " " + key);
                if (env.contains("DM_VK_CRASH_RECOVER_V46=1") != crash) throw new AssertionError(id);
                if (env.size() != expected || !env.contains("DM_VK_SHARED_FILTER_LOG=1") ||
                        !env.contains("DM_VK_PRUNE_MS=3") || !env.contains("DM_LSFG_INPUT_COPY=1"))
                    throw new AssertionError("Missing shared defaults " + id);
                for (String line : env)
                    if (line.contains("BOTW") || line.contains("FPS") || line.contains("RES_SCALE") || line.startsWith("DM_LSFG=") ||
                            line.startsWith("DM_VK_CHUNK=") || line.startsWith("DM_VK_CHUNK_PASS=") ||
                            line.startsWith("DM_OPMODE=") || line.startsWith("DM_VK_DRIVER="))
                        throw new AssertionError(line);
                env.clear();
                env.add("DM_VK_PRUNE_MS=0");
                Fg45Defaults.add(id, true, env);
                Fg45Defaults.add(id, true, env);
                if (env.size() != expected || env.contains("DM_VK_PRUNE_MS=3") || !env.contains("DM_VK_PRUNE_MS=0"))
                    throw new AssertionError("Preference lost " + id);
            }
            env = original;
            boolean botw = id.equals("01007EF00011E000");
            if (BotwDefaults.applies(id) != botw || env.isEmpty() == botw)
                throw new AssertionError("Incorrect BOTW defaults for " + id);
        }
        if (!ids.contains("01007EF00011E000") || !ids.contains("010073401175E000") || ids.size() < 2) throw new AssertionError();
        System.out.println("BOTW defaults isolation passed for " + ids.size() + " profiles");
    }
}
