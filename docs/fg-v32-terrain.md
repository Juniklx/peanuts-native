# FG-V32 • BOTW terrain sampling experiment

BOTW 1.9.0 on the S24 FE with RADV Xclipse 1fb017b at 1x. The V31 trace records sampler 337 on the terrain array at binding 1 (1024 × 1024, four levels, eight layers, R16_UNORM) and 292 on binding 2 (256 × 256, one level, eight layers, RGBA16_UNORM). Both requested linear filtering and received nearest filtering. The trace does not establish the cause of the visible ridges.

For the observed uking_terrain vertex keys, reconstruct bilinear filtering from four explicit samples, preserving array layer, wrap and nearest mip choice. The extents, zero bias and mip limits are assumptions based on the traces. The second binding is enabled only on the three keys seen using RGBA16 there. Some other keys read RGBA8 instead. No edits to the on-disk shader pack, water, UI, frame generation or fragment shaders.

Check the log for FG-V32 terrain and applied=1 on the relevant shaders. Zero sites or applied=0 means the translator did not match that form. DM_VK_BOTW_TERRAIN_V32 defaults to 3 for BOTW. Set to 1 for R16 only, 2 for RGBA16 only, 0 to restore V31 filtering. Restart after changes. Compare the same hillside, direction and lighting, watching for steps, floating rocks, seams and GPU cost. The shrine artifacts need a separate investigation.
