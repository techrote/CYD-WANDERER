# Roof Atlas evidence index

[Orientation 005 prerelease](https://github.com/techrote/CYD-WANDERER/releases/tag/roof-atlas-orientation-005) · [COM13 original image and measurements](https://github.com/techrote/CYD-WANDERER/tree/5ba412931ae112f9c02be95492fcb7d65042b98b/experiments/roofed-portrait-240x200/orientation-005) · [Host gallery](https://techrote.github.io/cyd-evidence/#com14)

The release uses the COM13 app from the qualified archive. The COM14 receipts below belong to Fullscreen 001. The 16 gallery renders illustrate that earlier source and are separate from the orientation benchmark.

Reconciled 23 December 2026. Evidence-only update on the existing renderer
review [#23](https://github.com/techrote/CYD-WANDERER/pull/23).
The three records below describe different workloads and revisions.

| Run | Exact source | Scope and openable evidence |
| --- | --- | --- |
| Earlier fixed 240×200 viewport | [aa8b0459](https://github.com/techrote/CYD-WANDERER/commit/aa8b04593ff4a221653b8c3a6d23a1b0589e7714) | 48,000 samples; [host witness and retained output](https://github.com/techrote/CYD-WANDERER/tree/5ba412931ae112f9c02be95492fcb7d65042b98b/experiments/roofed-portrait-240x200). Host equality is not board FPS. |
| COM14 Fullscreen 001 | [5ff82123](https://github.com/techrote/CYD-WANDERER/commit/5ff821232d3c126322b72dbc7bc87658e8b3ff93) | Recovered [bench](evidence/roof-atlas/com14-fullscreen-001/com14-fullscreen001-bench.json) and [flash receipt](evidence/roof-atlas/com14-fullscreen-001/com14-fullscreen001-flash.json); full panel with adaptive sampling. |
| COM13 Orientation 005 | [e132eca6](https://github.com/techrote/CYD-WANDERER/commit/e132eca60475f6a5d2753f8ce89dd5cc904637eb) | [Board comparison](https://github.com/techrote/CYD-WANDERER/blob/5ba412931ae112f9c02be95492fcb7d65042b98b/experiments/roofed-portrait-240x200/orientation-005/COM13.md); four orientation passes, Auto 3 Settle. |

## Recovered COM14 Fullscreen 001 binding

Source `5ff821232d3c126322b72dbc7bc87658e8b3ff93`, Git tree
`a71aef973e37b9721c1f3a297a87f8720f140c55`, source fingerprint
`59f5d8d4d8a3b228864588a7a9717122ec8dae9cb529e2ce4bdbbc08af8988c2`.
The local clean build receipt names `cyd-roofed-atlas-fullscreen-tritier`.
All 46 recorded project build inputs were independently rehashed and match.
Read-only verification found the expected Fullscreen identity and fingerprint
inside its 500,208-byte app. SHA-256
`9d84af4fcde02345ef72bc03f3453853c863861ec939fb617de5042e10fe1483`
matches the flash receipt; its recorded image MD5 readback is
`1732ed92c04637686899e235eab1b859`. The app-only receipt uses `0x10000`,
records protected layout and no prior app backup. No firmware is added here.

The qualified branch remains `5ba412931ae112f9c02be95492fcb7d65042b98b`.
Git ancestry verifies 0/6 divergence: Fullscreen 001 is already six commits
behind it. The older detached Fullscreen worktree is clean; no absent,
uncommitted predecessor source was found to preserve.

## Recorded bench rows

| Mode | Rows | Rays / frame | Projection median ms | Present interval median ms |
| --- | ---: | ---: | ---: | ---: |
| auto-idle | 3 | 76,800 | 267.083 | 279.041 |
| auto-straight | 3 | 19,200 | 88.996 | 101.000 |
| auto-turn | 3 | 8,560 | 42.065 | 57.000 |
| fixed-half | 3 | 19,200 | 88.999 | 101.010 |
| fixed-third | 3 | 8,560 | 42.076 | 57.000 |
| fixed-quarter | 3 | 4,800 | 25.295 | 42.002 |

All 18 rows record zero drops and native aborts, 30 panels, and a 79,224-byte
session. Native full-panel samples are 76,800; half 19,200; third 8,560;
quarter 4,800. The final fixed-tier rows have different poses, so this is not
a matched quality/FPS comparison. Firmware intervals do not establish optical
refresh, touch-to-photon latency, or perceptual hitch removal. These are the
historical receipts, not a new run. No matching original COM14 Fullscreen 001 frame was found in the available
Main VISI0NS/Diviner threads (including compressed history), retained WANDERER
intake artifacts or local graphics evidence. Nothing recovered binds a pixel
frame to this exact app/run; no substitute image is attached. This evidence-only
change is ready for review with that documented availability limit.

## Receipt integrity and availability

The two JSON files were reviewed for machine paths and unrelated private
content and retained byte-for-byte. Bench SHA-256:
`ed1399d3c35884863a08f3d0b57cea285f1334b74f8245eae8bad31f1d2e8b9c`;
flash SHA-256:
`5f58d52a88f1ae5f062b6b3f9d1ebc61e0bb2165909526503b4e251cd2d1214d`.
Private build logs, owner paths and firmware binaries were not copied.

The receipts and index merged in #23. Independent firmware reviews remain separate. [Renderer evidence and
PR lanes](RENDERER-EVIDENCE-2026-12-13.md) remains the owning crosswalk.

[CYD evidence gallery](https://techrote.github.io/cyd-evidence/#com14) indexes
these three distinct records and the separate Main review work. Receipt
attributes disable Git newline conversion so downloaded JSON retains the
original handoff byte hashes above.
