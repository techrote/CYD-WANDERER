# Flight research checkpoint — 8aa1e16

This checkpoint preserves measured comparisons and the adverse visual evidence
that prompted the final Basalt correction. It belongs to source
8aa1e16ad5b86ed4f3f6ab8eedfe1a8a188a7eb2. Later geometry, package or evidence heads
must identify their own results; this checkpoint is not relabeled as their run.

## Source and measurement custody

The measurements were independently read from the completed
[media job 147866592594](https://github.com/techrote/CYD-WANDERER/actions/runs/48175865742/job/147866592594)
and its AVIATOR_EVIDENCE_SUMMARY line. The structured data are retained in
[8aa1e16-research-summary.json](8aa1e16-research-summary.json).

The containing Actions media artifact is
[16225496110](https://github.com/techrote/CYD-WANDERER/actions/runs/48175865742/artifacts/16225496110),
named expeditions-media-8aa1e16ad5b86ed4f3f6ab8eedfe1a8a188a7eb2.
GitHub reported 19,167,104 outer-archive bytes and SHA-256
04953d3ca832493c6dbf9ec2fd6f597568a5ec5f155ada1322519ac4182f94f8.
That is the service's outer-artifact receipt, not an independently downloaded
inner ZIP claim. The parent distribution qualification owns extracted package
and source/image custody.

The host was an Intel Xeon 6975P-C with g++ 13.3.0
(Ubuntu 13.3.0-6ubuntu2~24.04). All times below are hosted implementation
observations. They do not measure SPI, LCD refresh, touch latency or physical
ESP32 execution.

## Compact-column storage: reject this implementation

The prototype limits each source column to 64 color runs and reserves 32 raw
column fallbacks. Its concrete arena is 49,296 bytes, compared with the retained
76,800-byte indexed image.

Across 480 actual source images, it accepted 462 complete frames and refused
235 columns across the remaining 18 frames. The observed maximum was 84 runs
in a column and 62 raw columns needed in one frame. Accepted frames compared
35,481,600 decoded source pixels exactly.

Median encoding was 0.049362 ms, with 0.079614 ms at p95. Median indexed
read-plus-hash was 0.078775 ms; compact decoding plus the same hash took
0.360971 ms. The compact reader was roughly 4.58 times as costly in this
measured scope, before its additional encoding.

The source image remained alive beside the prototype during this study.
Observed mode-plus-prototype storage was therefore 157,920 bytes. No on-device
memory reduction was delivered by this experiment.

Disposition: **NO-GO for the bounded 64-run/32-fallback implementation**.
Capacity failure prevents unconditional frame ownership transfer, and decoding
would burden row delivery. A future replacement needs both a proved capacity
or safe fallback contract and favorable target costs. It cannot silently reuse
these arena figures as deployed savings.

## Pitch and independent dense rays

The camera study used 24 ordinary level, climb and descent poses across scenes
0 and 3–7, including approximately ±14.00208 degrees of actual view pitch.
The alternative traces independent pinhole rays through the public heightfield;
it is not a volumetric cave renderer.

It classified 1,688,648 image pixels after its two-pixel silhouette exclusion.
With a 1.5-world-unit geometric margin, it flagged 29 terrain-without-ray-hit
cases and 273 sky-with-eroded-ray-hit cases. Those 302 differences remain in the
raw rows and colored comparison masks. They are not discarded, and this result
does not establish whole-image pixel equivalence or a zero-error projection.

The dense alternative traversed 185,698,018 terrain samples. Its per-pixel kernel
timer includes clock-call overhead; the production timer includes prepare, rows
and hashing. The sampling schedules and output work differ. Their timings are
useful cost observations, not a matched speedup ratio.

The production inverse-pitch transform remains selected. It keeps its bounded
source image and exact Reference/Balanced contract. This particular dense
alternative is **not selected as the embedded replacement**: it adds far more
sampling work and has no independent classic ESP32 timing or complete ownership
replacement.

An accounting defect in the original camera receipt was found during independent
review: the 1,600-byte row-workspace label omitted a simultaneous RGB24 comparison
row. Actual explicit row arrays total 640 + 960 + 960 = 2,560 bytes, or 111,184
bytes including the complete 108,624-byte Aviator object. The later helper reports
these scoped quantities and explicitly says the production indexed image was
not removed. Streams, compiler stack spills and general host runtime overhead
are outside that explicit-array count.

## Matched quality phases

The phase harness retained 144 frames per scene after eight warm-up frames,
advanced all three implementations with the same input, and rotated their order
equally: 48 samples in each order per quality and scene. It used the same
320×240 output, interpolation factor and scene seed. Timers exclude simulation,
output hashing, file I/O and any LCD transfer.

There are 3,456 retained raw rows. Reference and Balanced matched exactly on all
1,216 compared frames, including warm-up. Fast changed 1,197 of those frames,
so its lower cost remains an explicitly different quality choice.

Total prepare-plus-row times, microseconds:

| Scene | Reference median | Balanced median | Fast median | Balanced p95 | Balanced p99 |
| --- | ---: | ---: | ---: | ---: | ---: |
| 0 AMBER RIFT AIRWAYS | 302.666 | 300.454 | 252.885 | 408.039 | 467.479 |
| 1 CRYSTAL TIDELANDS | 263.783 | 265.186 | 214.471 | 366.001 | 471.353 |
| 2 FOUNDRY SKYLINE | 276.733 | 278.889 | 238.280 | 361.828 | 384.986 |
| 3 BASALT CROWN | 295.137 | 292.830 | 236.183 | 332.857 | 345.853 |
| 4 LANTERN ARCHIPELAGO | 308.601 | 304.152 | 236.402 | 368.188 | 387.464 |
| 5 AURORA ESCARPMENT | 280.116 | 280.679 | 237.229 | 366.546 | 389.363 |
| 6 CINDER TRANSIT WORKS | 283.370 | 281.225 | 226.853 | 305.914 | 328.256 |
| 7 SUMMIT OF QUIET | 250.827 | 250.880 | 201.183 | 339.655 | 354.143 |

Balanced median totals ranged from approximately 0.986 to 1.008 times Reference.
Some scenes were slower. This host run supports exactness and near-parity,
without a broad hosted speedup claim.

The actual target disassembly separately supports the arithmetic feasibility
decision: the scalar divide path has a direct Xtensa signed divide instruction.
The corrected-reciprocal comparator needs a larger instruction sequence and
wide correction work. Static instruction shape does not establish elapsed
target cycles. The shipped narrowed ray products are bounded below INT32_MAX
and retain the wide Reference path.

## Controller journeys, slow motion and optional routes

The five new primary campaigns and both optional spires per sector completed
through actual Engine key routing. The optional-route witness made 24,004
checks. Every route in that witness finished without terrain contacts.

| Scene | Primary ticks | Optional exploration ticks | Combined fixed-step seconds | Contacts |
| --- | ---: | ---: | ---: | ---: |
| 3 | 2583 | 937 | 58.67 | 0 |
| 4 | 3819 | 1015 | 80.57 | 0 |
| 5 | 3903 | 1679 | 93.03 | 0 |
| 6 | 3844 | 1064 | 81.80 | 0 |
| 7 | 3469 | 1676 | 85.75 | 0 |

These are efficient automated navigation paths through the same controls.
Fixed-step seconds describe simulated progression; they are not elapsed human
play or an estimate of an owner's exploration session.

The prolonged contour witness entered the real first channel, selected the
one-cell/s speed through ordinary keys, circled for 70,000 ticks, and then
completed the campaign and landed. The distance counter saturated at 1,528,320
Q16 units and the hold timer at 65,535. Maximum circling excursion was 1.526438
cells. It still needed to travel to the actual endpoint; no counter wrap or
time-only completion occurred. It then finished through 12,278 further ordinary
ticks, with no contacts.

Five complete keyboard films and one complete single-contact film passed.
The one-contact film uses normal drag, release, cruise and LAND events. It
requires no second touch.

The slow-turn probe records a one-pixel horizontal pointer displacement:
720 actual 60-Hz simulation frames, 719 changed frames after the first, zero
consecutive repeated frames and zero zero-yaw steps. Heading increments ranged
from 0.0002875328 to 0.0003834963 radians. The idle probe recorded 720 unchanged
frames. These observations distinguish deliberate low-rate motion from idle
flicker for those actual trajectories.

Every film has a frame CSV containing pose, heading/pitch, clearance,
displacement, RGB565 hash and changed-pixel count. These hashes/counts include
the complete Engine frame and its HUD. They are not a claim of physical
subpixel LCD output. The previous-frame comparison buffer is a 153,600-byte
host-only recording allocation.

## Adverse Basalt view and ensuing correction

The high-survey capture below is an actual ordinary-key journey frame. Its
uniform purple field is largely the scene's flat height-76 exterior rim. From
the survey altitude of 32, that surface projects above the view, hiding the
skyline. Nearby rust-colored terrain is also poorly separated from it.

![Actual Basalt high-survey frame before the correction](8aa1e16-basalt-survey-before.png)

The selected correction changes only new Basalt: cool basalt lane colors,
warmer rust faces, clearer distance fog and an authored stepped exterior rim.
The other seven maps/opening mode frames are frozen by exact hash checks.
A read-only reconstruction of the former rim must recover the old Basalt
world hash, proving that every interior height and material remains unchanged.

Four cardinal boundary approaches and repeated outward climb/descent attempts
exercise the new rim candidate. Its fresh native, sanitizer, camera and media
results must be read on the subsequent source head before accepting the visual
correction. The image above stays as evidence of the actual defect.

## Remaining physical gate

Physical LCD appearance, touch feel, displayed cadence, minimum/free heap,
stack high-water and DMA/worker/input timings remain **NOT RUN**.
No board, serial, reset or flash operation took place in this study.
The disposition remains Experimental / Draft / HOLD.
