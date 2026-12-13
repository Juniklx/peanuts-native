# FG-V30 • BOTW 1.9.0 fixed 3D resolution

On Android the BOTW profile enables DM_BOTW_FIXED_V30=1. Restart the game after selecting 1.25x, 1.5x or 2x. Remove any manual DM_RENDER_SCALE=0.95 to use the full base. Lower manual factors continue to work. Set DM_BOTW_FIXED_V30=0 with DM_RENDER_SCALE unset to restore V29 game-controlled scaling. Other titles, other builds and lower Vulkan factors are unchanged.

The general Dynamic resolution slider is for profiles with drs_ctl. This title uses two Peanuts frame-step stubs, where 1.0 normally delegates to the game. The loader verifies the pair in an appended patch area before making 1.0 an explicit factor. Both zero checks are retained. No repacking or file edits on the device are required. An unrecognized pair logs a warning and keeps V29 behavior.

For a docked 1600×900 base the expected 3D sizes are 2000×1125, 2400×1350 and 3200×1800 respectively. The UI and output have separate sizes. Check the FG-V30 launch message and FG-V29 DRS windows during play, excluding frames without a measured scene. Test moving the camera and holding it still. A fixed scene removes the game's ability to reduce pixel load at a slow frame.
