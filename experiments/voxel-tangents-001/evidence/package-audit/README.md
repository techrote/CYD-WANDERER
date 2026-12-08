# Independent distribution audit

**Experimental / Draft / HOLD. No serial port, physical board, flasher process
or firmware executable was used in this audit.** This directory records the
software gates and the independent review that corrected a packaging helper.
The parent will bind the final repackaged archives in a separate strict audit;
the preliminary archive identities below remain distinct.

## Retained results

| Evidence | Scope and result |
| --- | --- |
| `verifier-selftest.json` | 47 checks passed: unsafe ZIP names, Windows collisions, symlinks/special files, CRC corruption, exact manifests, real ESP32 image/partition/ELF formats, embedded WASM, offline dependencies and actual Git source binding for both production and package-only inputs. |
| `initial-distributions-ba9fcb8.json` | Both actual preliminary distribution ZIPs passed fresh extraction, CRC, all-file hashes, independently reconstructed production input inventories, Git blob identities, build-output binding and structural checks. |
| `flash-guard.json` | Corrected repository helper passed 24 injected cases; every process, version query and confirmation boundary was mocked. The three default validation paths called no process or hardware operation. |
| `negative-fixture-storage-limit.json` | An optional additional original-helper counterexample stopped during fresh extraction because storage filled. No execution or pass is claimed for that attempt. Completed required gates were unaffected. Disposable test copies were removed; successful test suites now clean their own temporary copies. |
| `source-receipt.json` | Exact audited source-file and retained-evidence hashes. Workspace HEAD is context, while the explicit file hashes identify review code that had not yet been included in the next source checkpoint. |

The initial browser archive is SHA256
`076b4a4136f553b860c675f8aa86266fffe75e7353d83398c1e48dca47d11fc6`;
the initial firmware archive is
`0827096aac6a6784a37d1d94bb8291885318de7295d30e62d530f5e3e4750311`.
Both identify source commit
`ba9fcb8f2466be1a0a30761788c8f627c84e3ec5` and tree
`6c23906ac47ad37df7ea9a7822b9438891e15060` for their compiled inputs.
The browser extraction subsequently passed genuine Firefox execution: see
`../package-browser-firefox/` for all 28 checks and eight completed ordinary-input
routes, tied to that exact archive. Static resource inspection alone is not
reported as browser execution.

## Concrete review corrections

The original optional flashing helper hashed only files listed in its manifest,
then used the four expected image files without requiring their inclusion in
that list. Removing an image entry could therefore omit its integrity check.
The actual preliminary package was complete and intact, but the helper needed
to reject that malformed case before a later owner-directed physical operation.

The corrected helper derives the complete inventory from disk, rejects links
and special files, requires all selected-mode artifacts, and binds produced
images to the build receipt whose digest is recorded in SOURCE. Framework
`boot_app0.bin` is independently pinned as OTA-selection data. It validates
the stock four-image layout and rechecks all bytes after confirmation, before
constructing a write command. The guide now correctly calls the 1,310,720-byte
`app0` partition the first OTA application slot.

Injected tests cover missing identity arguments, an unpinned esptool version,
MAC mismatch, ROM-read rejection, declined confirmation, the intended command,
omitted or changed images, manifest/receipt disagreement, wrong OTA data,
symbolic links, altered offsets and an image changed during the prompt. The
intended write case is intercepted by a fake subprocess function; it verifies
command construction only. No real subprocess is launched by these tests.

The packager initially checked compiled source inputs but copied guides,
notices, media and its own generator from the working tree without binding
those extra bytes to the claimed candidate. The revised packager checks every
such input against Git, rechecks it after copying, and records two explicit
SOURCE maps: `package_inputs` identifies each experimental source path and
SHA256; `package_files` identifies the source of each copied archive member.
The independent verifier rejects unexplained extra/omitted copies, changed
inputs, a generator mismatch, donor identities differing from committed intake,
and stale human-readable checksum lists.

The browser package contents were also brought into line with its frozen guide:
the packager includes six native MP4 recordings, Sideworld GIFs, ordinary input
traces and their sidecar receipts, in addition to the actual atlases. Final
archive acceptance still requires a fresh extraction of that assembled result.

## Verification boundaries

`tools/verify_packages.py` checks each supplied ZIP independently of its manifest:
one named root, safe unique member paths, bounded fresh extraction, CRC, exact
inventory, SHA256 and a second hash pass over extracted files. In its default
mode, it checks the candidate commit/tree/base and every production input against
actual Git blobs. `--no-git` is explicitly reported as PARTIAL.

The expanded whole-package regression fixture uses a disposable Git object
store containing actual current input bytes and a clearly labelled synthetic
test commit. It changes no shared branch or ref. That fixture checks the
verifier while new packaging files await their source checkpoint. Genuine
distribution qualification always uses the real claimed candidate commit.

Browser checks inspect the embedded WASM binary, its default local decoder,
required resources and offline launcher. ESP32 checks parse the image segments,
XOR and SHA256 trailers, chip/flash headers, partition MD5 and image fit. They
cross-check the application’s embedded ELF digest, the mode-specific ELF/map,
and resource descriptors decoded independently from the actual Xtensa ELF.
Copied framework OTA data is kept distinct from build-produced images.

The browser and native timings remain hosted measurements. Parsed static RAM,
task payloads and image fit do not establish free/minimum runtime heap, actual
LCD output, touch calibration, input latency or physical frame cadence. Every
physical acceptance item remains NOT RUN.

## Reproduce

From `experiments/voxel-tangents-001`, after native/web/firmware artifacts exist:

```sh
python3 tests/test_package_verifier.py
python3 tests/test_flash_guard.py
python3 tools/verify_packages.py \
  build/distributions/CYD-VOXEL-TANGENTS-001-BROWSER.zip \
  build/distributions/CYD-VOXEL-TANGENTS-001-FIRMWARE.zip \
  --report build/package-verification/final.json
```

The full strict audit needs the claimed Git objects locally. It executes no
packaged scripts, firmware or serial operations. The flasher guard suite imports
the reviewed repository helper and injects every subprocess boundary before
calling its entry point. Passing disposable fixtures are deleted after their
receipts are saved; failed fixtures remain available for diagnosis.
