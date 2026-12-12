# Lane C — transport, target delivery and remaining fault boundary

**Draft/HOLD. Thirteen isolated ESP32 application packages were compiled,
linked, source-bound and image-validated. Physical boot, throughput, optical
scanout and input-to-photon were not measured. The mandatory bounded-wait gate
is NOT SATISFIED by the inherited LCD, touch and worker paths.**

The delivery result is six Crystal Run images, five Roofed Atlas images and
two plain Longwood images. The separate large Longwood mesh linked an image
but failed its predeclared lab memory admission check, so it has no owner
application package. The optional wire-palette target is packaged only for
Crystal Run; Atlas/Longwood wire comparisons were host-qualified and were
**not built as target packages**, rather than failed target attempts.
The complete immutable identity list is
[FINAL-DELIVERY-MANIFEST.json](evidence/FINAL-DELIVERY-MANIFEST.json), SHA-256
`3251eceee742a2a1d7b2f29784563d5abacc1ea72cd045f85610774e3581663c`.

## What the transport experiment changes

`CAVERN_WIRE_PALETTE=1` adds two pre-swapped 256-entry RGB565 palettes. The
renderer gathers the required SPI-order pixel directly during clean landscape
world conversion. HUD, pause/menu and portrait composition use the established
native-colour path followed by exactly one swap. Clock qualification still
uses the original native-order sink. No queue, task, DMA buffer, extra overlap,
save migration or driver timeout was introduced. The implementation is in
[`Session::renderWireRow`](../../voxel-frontiers-003/cavern/session.hpp),
[`Cavern::renderRow`](../../voxel-frontiers-003/cavern/cavern.cpp) and the
[existing ESP32 adapter](../../voxel-frontiers-003/vendor/visions/src/esp32.cpp).

The added palettes cost 1,024 bytes and 512 swaps per palette construction or
reset. For HUDless native output, the separate 76,800-element swap pass is
removed: 153,600 bytes of loads and 153,600 bytes of stores in the source-level
operation count. LCD payload remains 153,600 bytes. The linked wire image adds
2,080 app bytes, 1,024 Session bytes and a net 24 static DRAM bytes relative to
the matched scalar image. These are compiled resource differences, not a
device timing result. See [target observations](evidence/target-observations.json).

The actual linked `LovyanStreamSink::submit` is 345 bytes in the scalar control
and 346 in the wire target, with the same 160-byte entry frame. The swap helper
remains linked for ordinary/qualification paths; it is 39 bytes. A condition on
the sink's wire-order state bypasses its call for the candidate's world rows.
The wire row wrapper is inlined into the concrete Scene adapter, whose linked
body is 228 bytes with a 32-byte entry frame. Source and instruction evidence
therefore distinguish a bypassed world-path operation from the mere presence
of a helper in the binary. The raw evidence archive includes that adapter's
actual disassembly; no instruction count is converted to cycles or FPS.

## Host output and conversion measurements

Full qualification compares **812 Crystal + 260 plain Longwood + 284 Atlas
native frames**, plus 24 separate presentation/menu guards. In total,
**105,984,000 RGB565 wire pixels** match the reference after one swap. Scene,
movement/save witnesses, fresh sample counts and 40,680 retired/ended-strip
guards pass. The test of the actual adapter and pipeline passes 16 native/HUD
pairs and 60 explicitly released I/O failures. Negative controls detect a
double swap, double submit and writes through a live borrowed DMA pointer.
These are host contract tests, not peripheral or RTOS emulation.
[Qualification receipt](evidence/host-qualified/receipt.json).

The same full suite passes AddressSanitizer, UndefinedBehaviorSanitizer and
float-cast checks. LeakSanitizer cannot operate under this executor's ptrace
instrumentation; its failed attempt is retained, and the successful sanitizer
run explicitly disables that check. No leak-check success is claimed.
[Sanitizer receipt](evidence/host-sanitized/receipt.json).

The conversion benchmark is deliberately narrower than full projection
qualification: Crystal spawn/H, all four shape modes, range 128 and both HUD
states; two plain Longwood views at range 96; two Atlas views at range 48.
Each arm uses the same already prepared strip. There are eight warm-ups,
32 alternating ABBA/BAAB groups and 32 conversions per timed strip batch.
Thirty strip estimates are summed to express frame-equivalent conversion work.
Projection, LCD submission, DMA, input and physical presentation are excluded.
CPU affinity is 6 and host floating-point flags remain strict. The runner and
raw CSV retain every slow group and outlier.
[Protocol](wire_bench.cpp), [raw results](evidence/host-qualified/receipt.json).

| Scene / HUD | Groups | Median paired candidate/reference | p95 ratio | p99 ratio | Slower groups |
| --- | ---: | ---: | ---: | ---: | ---: |
| Crystal, hidden | 256 | 0.850423 | 1.04753 | 2.85116 | 17 |
| Crystal, visible | 256 | 0.997320 | 1.16472 | 1.43851 | 122 |
| Plain Longwood, hidden | 64 | 0.818504 | 1.00236 | 1.07909 | 4 |
| Plain Longwood, visible | 64 | 1.005950 | 2.32989 | 2.59048 | 35 |
| Atlas, hidden | 64 | 0.812253 | 0.97740 | 1.01575 | 3 |
| Atlas, visible | 64 | 0.975613 | 1.10532 | 1.12478 | 23 |

Crystal HUDless conversion p50 is 41.6892→35.208 microseconds on this host.
Its worst paired ratio is 13.7208. These data support useful work removal;
they do **not** establish a robust tail improvement. HUD timings provide no
consistent improvement. The small Longwood/Atlas samples have especially
limited tail resolution. None of these desktop percentages is applied to
the retained COM9 conversion or projection times.

## Real target builds and storage

The clean source pins are controls
`ae5675796c3487be1a1ffaa837423f1087fa46f0`, exact prefix
`657a3ad390a6bc6463f3f8cbefd3db369e7b24c4`, mesh
`f0a900e203e4637c278364235f9fdef39a9852ea`, and wire
`e0533435150362255e721330062f19efa1e47e6b`. Later evidence commits do not
change those image identities. All primary targets select fresh 320×240
landscape, HUDless, 40 MHz LCD and requested 240 MHz CPU. Atlas retains its
ordinary save loading; plain Longwood excludes ShapeLab. SurfaceReworked is
32, with vertex lighting, corner cache and four-row jobs. Atlas defines
`CAVERN_STRATA_DEMO`, so its projection-sharing request also starts enabled;
an unconditional `v` toggle would change the intended comparison.

| Scene / backend | App bytes | Linked Session bytes | Static DRAM bytes | Explicit game + DMA + declared stacks |
| --- | ---: | ---: | ---: | ---: |
| Crystal original DDA control | 474,688 | 32,520 | 25,520 | 55,048 |
| Crystal scalar control | 474,832 | 32,520 | 25,520 | 55,048 |
| Crystal exact prefix | 476,512 | 32,532 | 25,520 | 55,060 |
| Crystal mesh serial | 490,912 | 84,856 | 25,520 | 107,384 |
| Crystal mesh joined | 491,904 | 84,856 | 25,520 | 107,384 |
| Crystal wire palette | 476,912 | 33,544 | 25,544 | 56,072 |
| Atlas original DDA control | 490,272 | 28,340 | 25,488 | 50,868 |
| Atlas scalar control | 490,320 | 28,340 | 25,488 | 50,868 |
| Atlas exact prefix | 492,096 | 28,352 | 25,488 | 50,880 |
| Atlas mesh serial | 505,680 | 80,672 | 25,488 | 103,200 |
| Atlas mesh joined | 506,624 | 80,672 | 25,488 | 103,200 |
| Plain Longwood scalar | 469,360 | 31,176 | 25,480 | 53,704 |
| Plain Longwood exact prefix | 471,152 | 31,188 | 25,480 | 53,716 |

All linked images have 62,803 bytes of allocated IRAM sections. The last column
includes the Session, two 5,120-byte DMA strips, an 8,192-byte loop stack and a
4,096-byte worker stack. It excludes task control blocks, semaphores, peripheral
allocations and allocator metadata. It is **not** peak heap, free heap or a
largest-block measurement. Those runtime values remain unmeasured; the lab
adds explicit internal/DMA minima/largest-block and byte-unit stack telemetry
for a later authorized board run.
[Descriptors and full hashes](evidence/FINAL-DELIVERY-MANIFEST.json).

The large Longwood mesh has actual linked mode storage 144,848 bytes and
Session storage 144,952 bytes. It exceeds the **predeclared lab mesh 98,304-byte
admission budget** by 46,544 bytes. This budget is separate from the ordinary
renderer limits of 32 KiB for Longwood and 28 KiB for Atlas. It is not a
physical heap ceiling. Its linked image and app-to-ELF digest validate, but
post-link admission rejects delivery. No allocation or boot failure was
observed because no device was used.
[Blocked receipt](evidence/BLOCKED-LONGWOOD-RESOURCE-RECEIPT.json).

## What the Xtensa instructions establish

The installed packages resolve to PlatformIO 6.1.19, espressif32 7.1.3,
Arduino 2.0.17 / ESP-IDF 4.4.7, Xtensa GCC 8.4.0 esp-2021r2-patch5,
LovyanGFX 1.2.32 and the pinned XPT2046 source. Package manifests, actual
compiler driver/backend/binutils hashes, every compilation-database source,
selected linked precompiled SDK archives, flags and linker map accompany the
apps. This inventories declared components; it does not claim to hash every
host shared library or system header.
[Source audit](evidence/sdk-source-audit.json), [audit tool](audit_elf.py).

The first actual Atlas target build exposed a GCC 8 discarded-branch lambda
deduction problem that host GCC did not reveal. Nine explicit return types
fix it without changing expressions or branches. Old/new host objects are
byte-identical after removing only the differing source FILE symbol, and
all complete wire witness CSVs match. Both failed target logs and the recovery
evidence remain available.
[Compiler recovery](evidence/compiler-compatibility/receipt.json).

For the exact Crystal candidate, `rayPrepared` grows 1,101→1,453 linked bytes
while its entry frame stays 192 bytes. `startProjection` grows 1,067→2,030 bytes
and its entry frame 160→320. The actual row callback remains 288 bytes of
entry stack. RayOrigin grows 40→68 bytes, Projection 128→156, Cavern
32,420→32,432 and Session 32,520→32,532; RayHit stays 20. Static stack-relative
loads/stores are whole-function instructions, including locals and arguments,
not a per-ray spill count. These observations provide no target speedup.
[Final target observations](evidence/target-observations.json). The following
mesh function sizes are from Crystal target ELFs.

| Mesh version / function | Linked bytes | Entry stack bytes |
| --- | ---: | ---: |
| Initial `50fab81` projectMesh | 5,683 | 736 |
| Optimized serial `c62a30a` projectMesh | 6,372 | 800 |
| Final serial `f0a900e` projectMesh | 6,307 | 784 |
| Final joined `f0a900e` projectMesh | 6,346 | 800 |
| Final joined shading callback | 873 | 320 |
| Final meshShade | 520 | 64 |
| Final coherent surface-light function | 2,894 | 176 |

The initial selected-hit reconstruction function was 523 bytes, with a
128-byte entry frame and four static division-helper call sites. The optimized
shader decodes a winner only when its face changes and prepares the 13 possible
horizontal-plane depth divisions once per row. Horizontal winners load that
table; walls and diagonals still divide by their actual ray/plane denominator.
Clip intersections, perspective projection and continuous edge checks also
retain division. Rows dominated by walls still pay the horizontal preparation
cost. The target source locations of division calls are recorded in each
sealed package's `divide-call-sites.log`.

Division lowers to `call8 __divsf3`. The linked libgcc helper itself uses
Xtensa FPU instructions including `div0.s`, `maddn.s`, `mkdadj.s`, `addexpm.s`
and `divn.s`; it has a 16-byte entry frame. It is neither a single inferred
division instruction nor wholly software floating point. Static call sites
do not count dynamic invocations, and entry frames do not establish a complete
call-chain maximum. This is one reason host rankings cannot be turned into
ESP32 percentages.

Screen-coordinate division remains reusable setup work. This is a continuation
of the reviewed [prepared-columns/U-table predecessor](https://github.com/techrote/CYD-WANDERER/blob/d3671e89684f48d87207556880b4f725dd112cca/experiments/voxel-frontiers-003/research/prepared-columns-001/README.md),
which already compared a 640-byte 160-float flash table and a separate
1,280-byte per-Projection columns alternative. Native width would require a
1,280-byte U-table. It was not added here and would require separately matched
controls for both DDA and mesh. The current sources remain frozen.

## Source custody, app-only packaging and the owner gate

Each final ZIP contains exactly one `.bin`, the application; bootloader,
partition, OTA-selector and NVS images are omitted. Its intended target is the
classic ESP32 CYD profile, 4 MiB DIO flash at 40 MHz, with app0 at `0x10000` and
slot size `0x140000`. A later physical operator must verify actual board,
partition and active-app state. The archive supplies no flash authorization.

Validation checks ZIP CRC and member digests, exact Git source blobs/tree,
expanded flags, the embedded source fingerprint, classic ESP32 image headers,
XOR/SHA checksums, application-to-ELF binding and resource descriptors. Every
final package separately pins the stricter common protocol from public control
commit `ae5675796c3487be1a1ffaa837423f1087fa46f0`. It does not silently inherit
an older candidate-tree wording. Nine negative package controls still reject
tampering after outer ZIP hashes are refreshed, including changed mesh include
custody and changed protocol bytes.
[Negative controls](evidence/FINAL-PACKAGE-NEGATIVE-CONTROLS.json).

Clean historical source rebuilds remain distinct from the retained physical
apps. Both rebuilds are 528 bytes smaller in readonly data. Twelve embedded
SDK source paths are each 44 bytes shorter; code/IRAM/static-DRAM sizes match.
This accounts for the net size difference, not byte-for-byte reproducibility.
The original rollback remains
`a02114f434c0633997f4d128970c7a819d7012ba57fdff1765c734e5fb373e56`,
and the physical scalar comparator remains
`81a6155bca928dd27bdad1b6d58dd1efcf69da56780d17e37082d927785e93b0`.
[Historical comparison](evidence/historical-rebuild-comparison.json).

The LCD is SPI2/HSPI and touch is independent SPI3/VSPI in this board profile.
The installed Lovyan path uses Arduino HAL locks and direct register DMA, not
the queued ESP-IDF transaction API. Its command, submit, drain and cleanup calls
contain unbounded internal waits; touch HAL calls and foreground worker joins
do too. A timed-out boolean `wait` would falsely release a DMA loan, and a
timed-out worker return would invalidate borrowed stack contexts. The full
call-path analysis and retained-storage example are in
[WAIT-BOUNDARY.md](WAIT-BOUNDARY.md). The
[version-specific SPI contract](https://docs.espressif.com/projects/esp-idf/en/v4.4.7/esp32/api-reference/peripherals/spi_master.html)
requires storage lifetime through actual completion; a timeout is not release.

For later owner judgment, treat wire conversion as a third, small isolated
comparison after the matched scalar/exact and mesh review. Keep 40 MHz,
fresh native samples, the same scene/pose/range/shapes/lighting and both HUD
states. Match worker requests and confirm actual completed-frame worker use;
record dropped ticks and input gaps as well as queue drops. Abandon the wire
candidate for any byte difference, live-buffer violation, repeated tail/input
regression, or a saving too small to justify its resources and extra path.
Actual board gains, memory margins and bounded-fault recovery remain open.
