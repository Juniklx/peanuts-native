# BOTW half-resolution targets in FG-V27

A 1.5x FG-V26 capture showed 15 of 16 forced passes at 800x450. The 800x450
color and depth group includes a two-layer B10G11R11 attachment rejected by
the plain-2D rule. The log also records scale-downs at the other dynamic
half sizes. This suggests a mismatch with the 2400x1350 scene. It does not
identify the exact shader responsible for the artifacts.

The Android BOTW profile sets DM_VK_BOTW_HALF_V27=1. Only at 1.5x or 2x,
consider GPU-only, single-mip, single-sample 2D arrays at widths 640, 680,
720, 760 and 800 and height floor(width * 9 / 16). Only the two-layer
B10G11R11 with flags 0x8 and one-layer R8 with flags zero qualify. The trace
cannot confirm the target type of the R8 texture. No other target types
are enabled. Keep all normal pass, content, format and memory checks.
Preserve all layers on scale changes and read the requested layers through
a matching transfer image. No new filtering or shader translation.

## Device validation

1. Restart BOTW at 1.5x with the previous settings and DM_LSFG_CAPTURE_PAD=1.
   Use L3+R3 facing the same skyline. Export the manual capture and log.
2. Check for FG-V27 half up/down messages and the actual sizes recorded in
   scale-v26.tsv. At 800x450 expect 1200x675 when eligible. Inspect forced
   passes and any new scale-down reasons. Compare current and generated
   images separately and look for seams, displaced light, HUD changes and
   GPU time. Array reads using integer coordinates may still need shader work.
3. To restore the baseline policy set DM_VK_BOTW_HALF_V27=0 and restart.
   Remove the override to re-enable. Check 2x only after 1.5x is stable.
