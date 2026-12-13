# FG-V28 • BOTW render-target memory reuse

V27 logging showed slow create+bind calls for GPU targets in the 1280x720
through 1600x900 family while sizes changed. The aggregate timing does not
isolate driver allocation cost. Test allocation reuse without changing game
resolution, V27 eligibility, shaders, frame generation or pacing.

Android BOTW sets DM_VK_BOTW_REUSE_V28=1. Set it to 0 and restart to go back
to the V27 allocation path. The feature applies to 1.5x and 2x only. The
guest width steps by 80 and height is width times 9/16. Only single-layer,
single-sample, single-mip GPU 2D targets with flags 0x8 and no storage use
are eligible. The driver must allow non-dedicated allocations without
preferring dedicated ones.

The idle pool accepts only whole, plain, offset-zero allocations after
destruction of the last image. A hit needs the exact size and memory type.
The original image creation, content initialization and reference rules
remain in place. No view, descriptor, image or prior pixel content is cached.
Cap idle bytes at 64 MiB and 12 entries with a further 64 MiB margin under
the image budget. Trim on the existing periodic limit check under pressure
or after 120 frames on that check's clock. Return unused memory outside the
allocator lock. Drop the pool on a failed pool allocation and fall back to
the existing paths.

For a device test keep 1.5x and fixed 2x generation. Move through the same
outdoor area for a minute and export the log without a manual capture.
Compare FG-V28 reuse cumulative base and scaled hits, miss and hit times,
FG-V24 images create_bind, changes in scale-ups and p95 frame times across
similar moving sections. Check the castle silhouettes. Test on hardware
before inferring a performance improvement.
