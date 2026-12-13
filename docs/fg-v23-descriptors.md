# FG-V23 descriptor work

Based on 112b144c7f02. The experimental BOTW launcher enables DM_VK_WALK_SIMPLE and DM_VK_POOL_BIND_MEMO. Explicit overrides win. Set both to 0 to return to generic resolution and unconditional pool binding. Keep the FG-V22 pacing and visual settings for comparison.

Walk Simple uses the current queue's bases and reserved IDs. Direct single-element buffer, texture, image, driver, support and constant records preserve the current sampler handling and alignment rules. Table records, arrays and indirect kinds use the generic loop. The host differential test checks descriptor fields, guest read order, error text, count and pool flags.

Pool Bind Memo tracks graphics and compute independently. It requires the same command buffer, pipeline layout, pool set and optional feedback set. Feedback tracking runs for each pool use. Command-buffer changes, state invalidation, intervening no-pool work, absent pool and direct descriptor pushes from instancing, mesh emulation and NDSR invalidate the affected state. It never caches image contents or skips descriptor writes.

## Log interpretation

* FG-V23 descriptors reports effective settings. FG-V23 work reports direct and total resolved descriptor elements from successful walks and skipped versus issued pool bindings. The totals reset after each report. A scene without pool reads may have zero of both. Use the sampled walk time and real FPS at similar draw counts to estimate impact. Hit counts alone cannot establish a speedup.
* FG-V23 display accompanies presentation ID feedback. Intervals rounded to at least two refresh cycles are subdivided by whether the reported IDs are consecutive. Nonconsecutive IDs can include missing driver reports or failed requests. They cannot establish a dropped frame. Neither timestamps nor pacing are changed.
* Test on the same route as the heavy V21 run, including a scene with many draws, inventory and HUD text. Look for missing textures and check slow frames. No device FPS improvement has been established yet.
