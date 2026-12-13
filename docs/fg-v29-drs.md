# FG-V29 • BOTW 1.25x and dynamic resolution observation

The V27 run used DM_RES_SCALE=1.25. The 5/4 scale had been excluded by
both the V27 array exception and the V28 idle memory cache. FG-V29 adds
5/4 to the existing 6/4 and 8/4 policy in one header. The content checks,
single-sample and mip guards, memory type/size, 64 MiB cap, pressure
handling and driver exclusions are unchanged. The launcher leaves the
user's scale and frame-generation settings alone. No game patch or
resolution lock is applied.

At 1.25x a 1600x900 scene should become 2000x1125. The corresponding
800x450 HDR array becomes 1000x562 because the existing renderer floors
each scaled dimension independently. A change to 1280x720 should yield
1600x900 with an 800x450 HDR array. These are attachment sizes, not the
presentation size or a measurement of camera motion.

## Reading the log

The Android BOTW profile supplies DM_VK_BOTW_TRACE_V29=1. On the replay
thread, count each pass with matching level-zero color and depth dimensions
once. Use the most frequent eligible guest scene size in that frame and the
last observed actual extent at that size. For the matching two-layer HDR
array report its actual extent only if seen in the same frame. 0x0 means
no matching observation. Frame N is finalized on the first pass of the
next frame. Events are limited to four per 30 observed frames plus one
summary. The dimensions on the summary describe its last frame only.
The changes field counts guest scene size changes, including transitions
across a window boundary, not unobserved frames. Forced counts fallback
passes among the matching targets. No pixel readback or capture is needed.

## Device check

Use 1.25x with the existing fixed 2x FG. Alternate 15 seconds still and
15 seconds rotating the camera in one location, twice. Export the regular
log. Compare FG-V29 DRS against frame numbers from pace, FG-V28 reuse and
FG-V27 half. Avoid manual captures for this timing run. A correlation with
FPS alone cannot identify a cause or confirm the visual result.

Independent restart overrides for BOTW are DM_VK_BOTW_TRACE_V29=0 to mute
the new monitor, DM_VK_BOTW_REUSE_V28=0 to disable the idle pool and
DM_VK_BOTW_HALF_V27=0 to restore the original array policy.
