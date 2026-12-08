# Offline Firefox qualification

**Experimental / Draft / HOLD.** This folder retains the compact evidence from
the actual Firefox 153.0 run on 8 December 2026, 19:12:27–19:13:04 UTC.
The tested page loaded the shared C++17 engine compiled to embedded WASM from
`file://` in an offline browser context. It made no HTTP(S) requests and
reported no page or console errors.

The full suite passed all **28 checks** and completed **eight ordinary-input
routes**. `qualification.json` binds the exact browser, Playwright 1.62.0,
test script, source manifest, web build receipt, output files, traces and
retained screenshots. It preserves the complete check and route results;
only duplicate or additional screenshot entries were removed from this
compact copy. The original full-report SHA256 remains recorded.

## Exact candidate

| Identity | SHA256 |
| --- | --- |
| Source manifest | `43a2e11936954f19affc16033a04f2be2973def6173fed8d577673c46ee49f26` |
| Embedded WASM / tangents.js | `eef806efef6b1427590b450187202ff32123bae1ffb8e51736664139312a76bb` |
| Web build receipt | `12f40431c9c107471610399d4d510fd4e58be7b978e3e764f6f89850b071c04a` |

## What was exercised

Actual Playwright keyboard and pointer events exercised the browser's normal
input listeners and shared C++ input router. Checks covered keyboard movement,
held-key transition fences, responsive-scale picking, independently specified
16:9 canvas letterboxes, drag/tap separation, footer controls, a held Sideworld
walk-and-swipe-jump gesture with rearming, Aviator hover and cruise behavior,
rover stop, menu isolation, blur cancellation, scenario/seed/restart controls,
per-mode settings, 45 repeated mode replacements, and exact Reference/Balanced
pixels in all seven scenes.

Most checks use a deterministic test clock so observations do not depend on
machine scheduling. A separate 700ms check ran the ordinary browser RAF clock
and verified simulation progress. Blur cancellation dispatched the actual
browser blur event; it does not qualify operating-system window-manager
focus behavior. No physical resistive touch panel was exercised.

Complete routes replay recorded ordinary `Input` values through the real C++
WASM bridge. They never write player position, collision state, objective flags
or completion state. UI input is verified separately by the event tests above.

| Route | Simulation ticks | Result |
| --- | ---: | --- |
| Aviator / Amber Rift Airways | 1,102 | 5/5 gates, complete, zero collisions |
| Aviator / Crystal Tidelands | 1,330 | 5/5 gates, complete, zero collisions |
| Aviator / Foundry Skyline | 1,135 | 5/5 gates, complete, zero collisions |
| Sideworld / Prism Cut | 1,335 | 3/3 relays, complete |
| Sideworld / Mycelial Vault | 1,335 | 3/3 relays, complete |
| Sideworld / Relay Foundry | 1,343 | 3/3 relays, complete |
| Sideworld / Foundry service tunnel | 1,359 | 3/3 relays, complete |
| Relay Mesa / four relays and return | 2,037 | 4/4 relays plus return, complete |

## Visual and independent pixel evidence

Seven raw 320×240 canvas PNGs and one full evaluator page are retained here.
`comparative-atlas.png` arranges those source images at native size with captions
outside the game frames. Its receipt records the input and output hashes;
`tools/comparative_atlas.py` reproduces it without changing game pixels.

The native/WASM witness compares 64,000 Relay Mesa game pixels, excluding the
shared evaluator header and footer. Recovering RGB565 from both PNGs gives
**zero differing pixels**. RGB888 channels differ by at most one because the
native exporter floors RGB565 expansion while the browser rounds it.

An initial enlarged-suite run encountered a transient Firefox compositor
screenshot timeout. Its actual failure report is retained separately in
`../negative/firefox-compositor-timeout.json`. A fresh browser could capture
the affected scene, and the unchanged complete suite subsequently passed;
no check or runtime behavior was removed to obtain the pass.

## Reproduce

From the repository root, with Playwright and its Firefox runtime installed:

```sh
python3 experiments/voxel-tangents-001/tools/test_browser.py --browser firefox
```

The same script accepts `--browser chromium`, `--executable`, `--web-dir` and
`--output`, including an independently extracted offline package directory.
It rejects source drift and mismatched web output hashes. Retained trace
defaults work in a clean checkout. This browser result does not establish
classic-ESP32 frame rate, physical LCD output, DMA timing, minimum heap or
touch acceptance; those remain separate measurements.
