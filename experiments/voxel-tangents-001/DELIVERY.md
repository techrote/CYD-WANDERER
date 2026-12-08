# Exact delivered artifacts — Experimental / Draft / HOLD

The preferred distribution is the clean CI build of
**f6bffcf0a5f635e6dd6e3819a9bf587491f6a629**, tree
**eda 7ee378e5e1bebbce38fc41a8dac0df15f140d**.

[Draft PR #2](https://github.com/techrote/CYD-WANDERER/pull/2) ·
[Successful source-bound CI run](https://github.com/techrote/CYD-WANDERER/actions/runs/48146207444) ·
[Research report](RESEARCH-REPORT.md) ·
[Physical evaluation matrix](distribution/PHYSICAL-EVALUATION.md)

## Downloads and identities

The final chat provides the two downloadable ZIPs. The same clean CI archives
are retained inside the run's `voxel-packages-f6bffcf0...` artifact. Extract the
outer Actions artifact if downloading from GitHub, then extract the desired
inner ZIP. Do not mix firmware members from different builds.

| File | Bytes | SHA256 |
| --- | ---: | --- |
| CYD-VOXEL-TANGENTS-001-BROWSER.zip |5,987,531 |`a47d18f068ea409272cc2f93e3df74722985981c67628d4af3d940038dd47004` |
| CYD-VOXEL-TANGENTS-001-FIRMWARE.zip |16,180,575 |`32c8c213c59e1cbb2f74350e14b79981f8214c3e530812d4d88d80fa5a7a8f0c` |

The browser ZIP contains 54 files: the actual embedded-WASM evaluator, local
Windows launcher and guide, four actual-render atlases, six native MP 4s,
Sideworld motion GIFs, ordinary-input traces, attribution and source/hash records.
It needs no runtime server or network. Open `000PLAY.bat` on Windows or
`index.html` on another system. Keyboard and one-contact controls are documented
in the included START-HERE guide.

The firmware ZIP contains 42 files, including separate complete Aviator,
Sideworld and Relay Mesa images, matching ELF/map, target resources, receipts,
explicit flash layout and a verified-port helper. Default helper invocations
validate local files only. No port or physical board was accessed during this
campaign. All physical acceptance remains pending.

## Qualification of these exact bytes

| Gate | Result |
| --- | --- |
| Downloaded Actions artifact | Server SHA256 matches downloaded outer ZIP; CRC and safe extraction pass |
| Independent inner ZIP audit | Complete manifest and source/copy binding, checksums, embedded WASM, ESP32 image/partition/ELF/resource checks pass |
| Windows Chromium 151.0.7922.34 | Exact extracted browser ZIP;28 checks and 8 complete ordinary-input routes pass, 19:51:03–19:51:11 UTC |
| Firefox 153.0 | Exact downloaded/extracted browser ZIP;28 checks and 8 complete routes pass, 19:53:03–19:53:30 UTC |
| Cross-browser agreement | All seven raw scene images match pixel-for-pixel; all eight final states agree |
| Windows 000PLAY.bat | Command-dispatch smoke step passes; actual gameplay is qualified by the separate browser suite |
| Runtime network and browser errors | Zero HTTP(S) requests, page errors or console errors in both full-suite runs |
| Actual packaged firmware helper | All three default local-validation invocations pass; inventory unchanged; no serial access |
| Saved downloads retrieved again | Exact ZIP digests match; fresh independent extraction/source/image verification passes |

Evidence is in [evidence/package-final](evidence/package-final/README.md),
including actual Windows and Firefox reports, downloaded-artifact identities,
strict verifier reports, no-device helper records and readback results.

## Firmware applications and build-context difference

| Mode | Delivered application bytes | Application SHA256 |
| --- | ---: | --- |
| Aviator |411,216 |`065e227d6b0c1ea2da7bd8428ef492e62a350a1293ee69deb58f06f0626ec9e7` |
| Sideworld |407,920 |`56aa7b87331299aee7a6466da7a17b74e4d41b39d456103fc4c5f7dd7e3cc1db` |
| Relay Mesa |404,720 |`7290fbf7f3e283b10c57f951e182b64907093e9239684c07dfecc52edfdc9729` |

The clean CI applications are 304 bytes smaller than the earlier local artifacts.
Exact ELF/map inspection attributes 297 bytes to eleven shorter framework path
strings and seven bytes to reduced linker fill. Production source hashes,
static DRAM/IRAM, game/Engine sizes, DMA and stack payloads, and partitions agree.
Binary/ELF hashes and address literals differ and remain separately identified.
The earlier local ZIPs and their passing receipts are preserved as earlier
qualification; they are not substituted for the selected archives above.

Later commits record qualification and delivery evidence without changing the
compiled source checkpoint. `SOURCE.json` and each untouched build receipt bind
the exact candidate, inputs and outputs. The [CI firmware records](evidence/firmware/ci/artifacts.json)
identify the preferred images; the original local records remain alongside them.

## Scope of acceptance

These packages are playable, reproducible experimental software. They are not
physically admitted CYD baselines. LCD orientation/colour, real resistive touch,
displayed timing, heap margin, worker high-water, DMA/input gaps and repeated
on-board transitions remain NOT RUN. The documented pin/clock/memory contract
and software witnesses support a deliberate later owner evaluation, not an
automatic hardware action or a promise of board FPS.
