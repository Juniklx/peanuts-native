# FG-V22 graphics pipeline lookup

Based on FG-V21 500d856f246f. The previous session used the three descriptor options enabled. This experimental BOTW launcher now supplies them and the two PSO options by default. Explicit environment settings still take priority. Frame generation, timing, scale and UI shaders are unchanged.

The replay thread checks up to four recent graphics keys before taking the normal map path. Dynamic vertex input excludes va/vb, static input includes both. The cache keeps gval pointers with stable map lifetime. Each hit goes through gval_use and updates the entry used for synchronous recovery. A nonconsecutive busy or missing pipeline always goes through gfx_obtain. No persistent pipeline data format changes.

With pace logging enabled, FG-V22 PSO lookups reports counts after at least 100000 calls. last counts consecutive reuse, recent counts additional reuse, and full counts normal map lookups, including hits in that map. These counters do not measure saved time. Compare pipeline time per draw and real frame pacing with the same scene, fixed 30 to 60, flow 60, 1.5x resolution. Check HUD, inventory and moving vegetation. To return to the one-entry path use DM_VK_PSO_KEY_FAST=0 and DM_VK_PSO_RECENT=1. To disable all three V21 options also set DM_VK_STAGE_FAST=0, DM_VK_STAGE_HOT_V105=0 and DM_VK_DRAW_ENV_SNAPSHOT=0.

Run python3 peanuts/tests/test_pso_v22.py on a host with a C11 compiler. The test compiles the production lookup against a stand-in map. It does not exercise a Vulkan device or reproduce driver concurrency.
