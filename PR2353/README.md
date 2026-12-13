# PR 2353 | Fixed 2× recovery on Galaxy S24 FE

[PR](https://github.com/igawa6/peanuts-native/pull/2353) · [Build](https://github.com/Juniklx/peanuts-native/actions/runs/49138121391)

The source was 5e4926f597bbc7cfc669a0cf32cda49a59ba52e8, directly on c149a92ad90102fcf05dfca98fffd29315e9a6aa. The separate build workflow at 012967fe3278695e521782af1a900526a9c6b388 checked out that exact PR source. APK SHA-256 was 8a8eeef2a229e3055f5cc30d95d72cb56c7d9193bfa5fb9f76eb75d0421e3dd4.

Galaxy S24 FE (SM-S721B), Android 17, Xclipse with RADV Mesa 27.0.0-devel git-cc87fdf712. BOTW 1.9.0, main cd57b23fa4bbad65803d9788c01821ee. Fixed 2×, 30 fps cap, 50% flow, 1.5× scale, panel near 60 Hz. The only difference in the logged DM_ environment was DM_LSFG_FAST_RECOVERY (A=0, B=1).

| Run in collection order | Queue span (s) | Isolated events | Median queue delay (ms) | Median driver feedback delay (ms) | Thermal states |
|---|---:|---:|---:|---:|---|
| A1 | 211.53 | 7 | 1052.8 | 1234.3 | 0 |
| A2 | 208.60 | 6 | 1056.1 | 1475.3 | 0, 1 |
| B1 | 162.24 | 5 | 274.7 | 516.9 | 0, 1 |
| B2 | 213.10 | 8 | 315.9 | 408.6 | 1 |

## Tester observations

The tester used Samsung DeX and followed the same route in all four runs. The tester reported that gameplay felt smooth again sooner after hitches with Fast Recovery enabled. This subjective observation complements the timing measurements.

## Reproduction

Extract the ZIP and run `python3 analyze.py` with Python 3.9 or later. The script regenerates events.csv and prints both analyses. Each run CSV contains all queue and shown timestamps in ns relative to its first queue entry, with original log line numbers. The pace extracts include all 766 pace summaries across the four runs and selected configuration lines. Personal paths and unrelated log content are omitted.

In dm/gfx/vk_android/vka_present.c at this revision, presentID uses the ticket (line 1136) and generated images get ticket zero (line 1187). The primary analysis finds gaps over 100 ms between consecutive queue entries. It excludes the first 60 s, the last 1.5 s, gaps ending on a generated image, gaps with another gap less than 1.5 s away on either side, and events without a generated entry in the preceding three submissions. Each excluded gap has its first applicable reason in events.csv.

For each retained gap, measure from the first real submission after the gap to the next generated submission. Separately, match the real ID in the driver's shown records and measure from its actual timestamp to the next reported generated image (ID zero). This second measure can include missed or unreported images. The same zero ID is reused, so one cannot match each generated submission uniquely. Neither measure directly times pacer state changes. No SurfaceFlinger trace was collected.

## Results and limits

Pooled event medians fell from 1054.5 to 297.2 ms for submissions (71.8%) and from 1367.4 to 433.7 ms for driver feedback (68.3%). A sensitivity check detects gaps between consecutive real submissions instead, keeping the other filters. This gives 15 A events and 16 B events, with queue medians of 1053.9 and 285.1 ms (72.9% lower).

Two runs per setting, AABB order, varying thermal state, unequal durations. Events in a run are correlated. The logs support faster resumption in these sessions. They cannot establish a general FPS improvement, fewer stalls, or the absence of artifacts. Adreno/Turnip testing is pending.
