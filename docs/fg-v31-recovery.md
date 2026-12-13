# FG-V31 • temporary Vulkan fallback on BOTW

The V30 session kept a 1600×900 guest base. At frame 1649 the mixed pixel read by shader ed714e24e14fabb4 required the D32 texture at 1x. Nine related targets followed. V30 retained the corresponding exclusions until exit. The existing changes counter tracks guest width only.

V31 still performs that conversion. For the observed blit-capable 2D attachment shapes only, eligibility can return on the next frame. A recurring conflict delays retries by 8, 60, then at most 300 frames. All original eligibility, pass consistency, copy and format checks remain. An unrelated incompatibility can still keep a shape at 1x. Use DM_VK_BOTW_RECOVER_V31=0 to restore V30 handling.

Test with the default profile, no DM_RENDER_SCALE override, and the same route at 1.25x. Check the recovery log and successive FG-V29 DRS window lines. The native, scaled and other counters partition measured frames with a detected scene. Event lines overlap the windows. At a 1600×900 base the scaled targets are 2000×1125, 2400×1350 and 3200×1800 at 1.25x, 1.5x and 2x. Full-scale rendering can increase GPU time and memory demand.
