package dev.nxnative.android;

import java.nio.file.Files;
import java.nio.file.Paths;
import java.util.ArrayList;
import java.util.HashSet;

public final class AllGamesDefaultsTest {
    public static void main(String[] args) throws Exception {
        HashSet<String> ids = new HashSet<>();
        for (String row : Files.readAllLines(Paths.get(args[0]))) {
            String id = row.trim();
            if (id.isEmpty() || id.startsWith("#")) continue;
            if (!id.matches("[0-9A-F]{16}") || !ids.add(id)) throw new AssertionError(id);
            ArrayList<String> env = new ArrayList<>();
            BotwDefaults.add(id, env);
            boolean botw = id.equals("01007EF00011E000");
            if (BotwDefaults.applies(id) != botw || env.isEmpty() == botw)
                throw new AssertionError("Incorrect BOTW defaults for " + id);
        }
        if (!ids.contains("01007EF00011E000") || ids.size() < 2) throw new AssertionError();
        System.out.println("BOTW defaults isolation passed for " + ids.size() + " profiles");
    }
}
