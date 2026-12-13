# FG-V24 display timing and image diagnostics

The FG-V23 test session had 4,926 intervals on a single reported refresh and no advancing display time. The nominal driver period was 16.687 ms. The 5,370 counted presents in the panel summaries had no grid target. These numbers do not establish physical display FPS or the cause of the invalid reports.

## Timing

DM_VK_FG_CLOCK_V24=1 is enabled for BOTW. It requires Frame Generation, display timing and the existing grid switches. Timestamps that are zero, repeated, backwards, over one second old or more than 50 ms ahead are excluded from actual reporting. Pending and expired IDs include unavailable measurements. Predictions never feed actual timestamps, ticket completion or measured rates.

If eight consecutive reports are invalid, the clock stops advancing for half a second or no estimate is available after a second, the presentation thread looks for a recent Android frame timeline prediction. The period comes from the validated driver refresh duration. When a prediction is unavailable the code maintains a nominal phase using the monotonic clock. With no valid period the existing timing path remains. The measured grid takes priority again when the panel estimator locks. Deadlines, real and generated tickets, GPU waits, fixed multiplier and video quality settings are preserved.

FG-V24 clock logs name the active source. Only measured indicates a driver-based phase. The Android and nominal sources guide scheduling. A grid target count is a request count. A display rate can only be computed from sufficient advancing display reports.

## Image work

DM_VK_FG_IMG_TRACE=1 enables the previous slow-image trace, plus FG-V24 images for frames with at least 32 creation attempts or 5 ms total, flushed on the next allocation attempt. Times are on the CPU. The last group may not flush before exit. FG-V24 slow draw reports sampled draws and pending image preparations over 2 ms. A negative scan time means unsampled. The phases can overlap the separate image measurements. Do not add those two reports together.

Use the same 1.5x, fixed 30 to 60, flow 60 setup as before. Check the clock changes, panel grid counts, transitions and normal gameplay. Set DM_VK_FG_CLOCK_V24=0 and DM_VK_FG_IMG_TRACE=0 for the V23 timing path without the added tracing. A switch of the timing mode reinitializes the estimator.
