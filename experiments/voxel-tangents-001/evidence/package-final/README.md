# Final distribution qualification

**The preferred delivery is the downloaded clean-CI browser and firmware pair.**
Both archives passed independent strict extraction and source verification,
including a second check after saving and downloading them again. The exact
browser ZIP passed complete gameplay qualification in Windows Chromium and
Linux Firefox. The firmware helper’s local-only default passed for all three
modes. No serial port or physical board was accessed; no firmware image was
executed.

Candidate commit: `f6bffcf0a5f635e6dd6e3819a9bf587491f6a629`  
Candidate tree: `eda7ee378e5e1bebbce38fc41a8dac0df15f140d`

## Preferred clean-CI archives

| Archive | ZIP bytes | Files | Extracted bytes |
| --- | ---: | ---: | ---: |
| CYD-VOXEL-TANGENTS-001-BROWSER.zip | 5,987,531 | 54 | 7,273,088 |
| CYD-VOXEL-TANGENTS-001-FIRMWARE.zip | 16,180,575 | 42 | 73,797,856 |

Browser SHA256:
`a47d18f068ea409272cc2f93e3df74722985981c67628d4af3d940038dd47004`

Firmware SHA256:
`32c8c213c59e1cbb2f74350e14b79981f8214c3e530812d4d88d80fa5a7a8f0c`

`ci-packages/artifact-identity.json` records the actual GitHub workflow,
artifact/job identities, downloaded outer-artifact digest and successful steps.
`ci-packages/verification.json` records the independent audit of the inner ZIPs;
`ci-packages/saved-download-verification.json` records the separate saved-file
readback audit. All final build receipts record `dirty: false`.

The browser contains the actual embedded C++ WebAssembly core, four atlases,
six native MP4 recordings, five Sideworld GIFs, ordinary input traces, sidecar
receipts, offline guides and license notices. These recordings remain separate
from the genuinely interactive game.

## Independent archive and source checks

The verifier checks safe unique paths, fresh extraction, ZIP CRC, the exact
manifest inventory, every SHA256 and byte count, and a second hash pass over
extracted files. Candidate commit/tree/base ancestry is checked through actual
Git objects.

The browser binds 26 production inputs and seven produced files, plus 45
package inputs and 43 copied files. Each firmware candidate binds 29 production
inputs and six produced artifacts. The firmware bundle additionally binds 13
package inputs and 11 copied files. Every source byte matches the claimed Git
tree. Generator, guides, notices, donor intake, media and copy destinations are
included; generated files and framework OTA data have separate explicit checks.
SHA256SUMS agrees with the actual inventory.

The audit independently parses classic ESP32 image headers, segments, XOR and
appended SHA256; partition MD5 and image fit; the application’s embedded ELF
digest; mode-specific ELF/map symbols; and compiler resource descriptors.

| CI candidate | Application bytes | Actual app0 slot bytes | Bytes remaining | Mode storage bytes | Engine bytes |
| --- | ---: | ---: | ---: | ---: | ---: |
| Aviator | 411,216 | 1,310,720 | 899,504 | 108,564 | 108,856 |
| Sideworld | 407,920 | 1,310,720 | 902,800 | 9,120 | 9,412 |
| Relay Mesa | 404,720 | 1,310,720 | 906,000 | 10,392 | 10,684 |

Each mode records two 5,120-byte DMA strips, a 4,096-byte worker stack and an
8,192-byte loop stack. Static DRAM is 25,176 / 25,176 / 25,180 bytes respectively.
These compiler and image facts do not establish runtime free/minimum heap or
physical display performance.

## Actual Windows and Firefox execution

The exact preferred browser ZIP above passed all **28 checks and eight complete
ordinary-input routes** in both environments:

| Environment | Version | Actual execution interval on 2026-12-08 |
| --- | --- | --- |
| Windows CI Chromium | 151.0.7922.34 | 19:51:03–19:51:11 UTC |
| Linux Firefox | 153.0 | 19:53:03–19:53:30 UTC |

`windows/ci-identity.json` independently binds the downloaded Windows report and
recorded extracted files to that CI ZIP. `ci-packages/browser/` binds the
complete Firefox run to its strictly verified fresh extraction. All eight final
route states agree, and the seven raw game scenes have zero differing pixels.
There were zero HTTP(S) requests, page errors, console errors or source/output
drift. The end-of-run drift gate was active.

The Windows batch launcher also passed its separate command-dispatch smoke
step. That step is distinguished from the actual Playwright gameplay run.
The retained `ci-chromium/` evidence additionally qualifies the same built web
bytes in Linux Chromium. Static WASM inspection is never counted as execution.

## Actual packaged local validation

`ci-packages/default-validation.json` records these real commands against the
freshly extracted preferred firmware package:

```sh
python flash_verified.py --mode aviator
python flash_verified.py --mode sideworld
python flash_verified.py --mode isometric
```

All three exited successfully. The exact inventory and all hashes still matched
afterward. No command included `--write`; the helper returned through local file
validation before any esptool version check, port access or device command.
Its SHA256 is
`e4284286680473b378b3bb68819ccb461a1a22ac63edc80b2ab237eaf4092689`.

The separate 24-case injected regression suite covers deliberate-write guards
without launching an esptool or device subprocess. The package verifier has 47
retained adversarial checks. Those review/test receipts are in
`../package-audit/`.

## Earlier local builds and the measured difference

Earlier local-build archives remain retained and independently qualified. They
are distinct artifacts and are not substituted for the preferred CI pair.

| Earlier local archive | ZIP bytes | SHA256 |
| --- | ---: | --- |
| Browser | 5,987,582 | `49179b93cc8e3bd75b13abf9fd74bd885140dd76bbf4efea1c46e425073bca7f` |
| Firmware | 16,208,063 | `b4344007f3deb95ac25e27d9696daa9658a65ac509710695b81a9f87d2beecdf` |

The root-level `verification.json`, `saved-download-verification.json`,
`default-validation.json` and `browser/` receipts refer to these earlier local
archives. Their browser passed all 28 checks and eight routes in Firefox at
19:48:51–19:49:16 UTC. The seven built browser files are byte-identical across
local and clean-CI builds; provenance and receipt bytes differ.

The local firmware applications were 411,520 / 408,224 / 405,024 bytes. The
compiler resource descriptors and every other allocated section size match CI.
`ci-packages/firmware-context-comparison.json` resolves the 304-byte difference
in each `.flash.rodata` section: eleven framework string sections shrink by
297 bytes in total, and linker fill shrinks by seven bytes. The actual string
payloads match after installation-path-prefix normalization and null-padding
removal. The reproducible witness is `compare_firmware_context.py`.

The earlier `resource-comparison.json` preserved a partial alignment inference;
the later map-and-ELF witness supplies the exact accounting. These are separately
built binaries with distinct address literals, ELF/debug identities and hashes.
No bit-identical machine-code or physical-behavior claim follows from source
and resource agreement.

## Scope

This evidence qualifies the specifically hashed archives and recorded software
executions. It does not authorize flashing or promote a baseline. The classic
CYD’s LCD, resistive touch, display cadence, input/DMA gaps, minimum heap and
repeated on-board transitions remain physical evaluation items marked NOT RUN.
Disposition remains **Experimental / Draft / HOLD**.
