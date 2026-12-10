package dev.nxnative.android;
public final class FgCaptureChordTest {
    static void check(boolean ok) { if (!ok) throw new AssertionError(); }
    public static void main(String[] args) {
        FgCaptureChord c = new FgCaptureChord();
        check(!c.event(1,1,true,0));
        check(!c.event(2,2,true,0));
        check(c.event(1,2,true,0));
        check(!c.event(1,2,true,1));
        check(!c.event(1,2,false,0));
        check(!c.event(1,2,true,0));
        check(!c.event(1,1,false,0));
        check(!c.event(1,2,false,0));
        check(!c.event(1,2,true,0));
        check(c.event(1,1,true,0));
        c.remove(1);
        check(!c.event(1,2,true,0));
        c.clear();
        check(!c.event(1,1,true,0));
        check(c.event(1,2,true,0));
        System.out.println("FG-V18 chord state tests passed");
    }
}
