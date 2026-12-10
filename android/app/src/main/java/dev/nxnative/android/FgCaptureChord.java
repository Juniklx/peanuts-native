package dev.nxnative.android;

import java.util.HashMap;

// Opt-in diagnostic buttons: both presses are reserved before guest dispatch.
// No delayed/replayed guest inputs. Latch until both buttons are released.
final class FgCaptureChord {
    private final HashMap<Integer, Integer> states = new HashMap<>();
    boolean event(int device, int bit, boolean down, int repeat) {
        if (bit != 1 && bit != 2) return false;
        int old = states.getOrDefault(device, 0);
        if (down && repeat != 0) return false;
        int held = down ? (old & 3) | bit : (old & 3) & ~bit;
        if (held == 0) { states.remove(device); return false; }
        boolean fire = down && held == 3 && (old & 4) == 0;
        states.put(device, held | (fire ? 4 : old & 4));
        return fire;
    }
    void remove(int device) { states.remove(device); }
    void clear() { states.clear(); }
}
