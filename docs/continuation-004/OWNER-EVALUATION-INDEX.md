# CYD exploration — owner evaluation index

**Recovered products: native 011, Voxel Frontiers 003 and Living Landscapes 003. Experimental / Draft / HOLD. Physical acceptance: NOT RUN.**

This index closes the interrupted predecessor handoff. Isolated 012/004 development does not supersede these selected products until its own qualification and independent selection. The execution workspace went offline during this continuation; authenticated source publication and hosted qualification continue. Published checkpoints and the recovered downloads below remain available.

## Download and start

| Product | Verified owner download | Windows entry point | What you are evaluating |
| --- | --- | --- | --- |
| Native WANDERER 011 | [CYD-WANDERER-011-Evaluation.zip](https://chatgpt.com/library?file_id=libfile_b3b1e3dfc7708191abf789c6999b8ff2&account_id=personal) | 000PLAY.bat starts the standalone native Windows application; 001BROWSER.bat opens the matching offline browser explorer. | Free exploration through Amber Rift, Amberbreak Forest and Low Squall, with signed cruise, independent steering and VIEW. |
| Voxel Frontiers 003 | [CYD-Voxel-Frontiers-003-Evaluation.zip](https://chatgpt.com/library?file_id=libfile_6df5f6880190819198b357f7e3ec25c2&account_id=personal) | 000PLAY.bat opens the portfolio; 001CAVE.bat opens The Roofed Atlas; 002REVIEW.bat opens actual recordings. | Aviator, Sideworld/Tideworks and Relay Mesa, plus a genuine roofed volume. Three standard firmware images and a separate optional cave research image. |
| Living Landscapes 003 | [CYD-WANDER-Living-Landscapes-Evaluation.zip](https://chatgpt.com/library?file_id=libfile_ab530e484ffc819194cc01de5dbc6cd6&account_id=personal) | 000PLAY.bat opens the complete offline adventure; 001REVIEW.bat opens its gallery. | Four complete journeys, sixteen reaches, shared reversible hydrology and permanent Rainward repairs. |

Extract each complete package. All browser games run their actual C++/WASM offline in Firefox or Chromium. Voxel and Living use the browser on Windows; native WANDERER additionally has a standalone Windows executable. Launchers do not access or flash boards.

## Recommended first play

**Native 011:** start Amberbreak Forest in 011 CRUISE. Hold left/right in the landscape, then lift and check that heading persists. Bottom throttle selects reverse/stop/forward and persists after lifting. VIEW is separate: lift before steering again. MENU exposes nominal movement speed, turn speed, sensitivity, legacy interaction, overlay and TREES REF/FIX. REF remains default. Keyboard arrows turn/select travel, Space stops, 1–3 select landscapes and H opens controls. The physical cause of the owner's 010 observation remains unresolved.

**Tideworks Return:** choose Enter Tideworks. A/D walks; Space operates nearby instruments/valves or starts jump/ladder movement; W/S gives ladder direction. With one contact, hold LEFT/RIGHT and swipe upward to jump, then release and use ACTION for a mechanism. Divert at the west cistern, inspect three instruments, raise the bridge at the eastern wheelhouse, return by the high bridge or lower service route, restore original flow and return to camp. Four archives are optional. After completion, reversible valves and saved completion coexist; the ending panel clears when leaving camp.

**The Roofed Atlas:** A/D turns, W/S moves, +/− adjusts pitch, Space/INSPECT uses instruments and ladders. Shift/STOP suspends climbing. Releasing STOP or closing a menu does not restart; fresh RESUME remembers direction. W/S plus a fresh action can override. Restore the high regulator, mineral instrument and pump, optionally visit the archive loft, then return through the western shutter to camp. The high bridge and lower nave occupy actual different vertical cells.

**Rainward Commons:** follow browser/docs/living-landscapes/EVALUATE-RAINWARD.md. For immediate review, import the supplied genuine completed-v3 journal through Restore, then Continue and choose Rainward IV in the atlas. Export existing progress first. Both repair orders and all nine water configurations remain valid; permanent repairs and the ending survive later water changes. The ending requires actual interaction at Rainward Lookout after traversal of the high road.

## Exact selected source and qualification

| Product | Commit | Tree | Hosted qualification |
| --- | --- | --- | --- |
| Native 011 | 0ad0603e0c5511a6be1c26ff9bdf12efefd953a0 | 3812af4c2b02fc90ccd16269fd5fe8f43c77534c | [9/9 jobs PASS](https://github.com/techrote/CYD-WANDERER/actions/runs/48637321587) |
| Voxel 003 | e4c1ebc0b7634cd96e2f226e806f2dc767860263 | c1f546898f2745ec9e615a10b43dba925af2cd94 | [15/15 jobs PASS](https://github.com/techrote/CYD-WANDERER/actions/runs/48649995658) |
| Living 003 | 1b17d3523ab399d8ddba6f8fa81ef9f12a02b7c0 | 7e49b4d9b77df81eb155873e706e280ec4959e14 | [5/5 jobs PASS](https://github.com/techrote/CYD-WANDER/actions/runs/48636109875) |

[Native PR5](https://github.com/techrote/CYD-WANDERER/pull/5), [corrected Voxel PR4](https://github.com/techrote/CYD-WANDERER/pull/4), and [Living PR3](https://github.com/techrote/CYD-WANDER/pull/3) retain the predecessor records. The final Voxel correction includes the separately compiled CYD cave image, late STOP/resume fixes, post-ending saves, direct artifacts, full controls and actual resource figures.

## Firmware and rollback boundaries

| Image | App0 partition bytes | Application bytes | DMA strips |
| --- | ---: | ---: | --- |
| Native 011 | 3,145,728 | 721,296 | 2 × 10,240 bytes |
| Aviator 003 | 1,310,720 | 439,904 | 2 × 5,120 bytes |
| Sideworld 003 | 1,310,720 | 448,064 | 2 × 5,120 bytes |
| Mesa 003 | 1,310,720 | 423,728 | 2 × 5,120 bytes |
| Roofed Atlas 003 research | 1,310,720 | 418,464 | 2 × 5,120 bytes |
| Living 003 | 1,310,720 | 571,424 | 2 × 5,120 bytes |

All use classic ESP32, stock 240 MHz CPU, stock 40 MHz LCD SPI, 4 MB flash and no PSRAM. Living additionally keeps its stricter 573,440-byte application gate (2,016-byte predecessor margin). Flash partition capacity is not runtime RAM.

Offsets are bootloader 0x1000, partition table 0x8000, boot-app0/OTA data 0xe000, application 0x10000. Equal start addresses do not imply compatible layouts. Use each selected image's matching components and receipts; identify the actual installed partition table before considering an app-only update.

No flash, reset, erase, bootloader entry or NVS change is authorised by this delivery. Preserve the known-good 008 board; historical COM13/COM14 labels do not identify current devices. A separately authorised Windows session must identify the board/source and preserve its firmware, partitions and NVS before changes. Rollback uses those matching preserved components. Published [008](https://github.com/techrote/CYD-WANDERER/releases/tag/wanderer-008) and [010](https://github.com/techrote/CYD-WANDERER/releases/tag/wanderer-010) remain immutable.

## Short physical check

The first useful native check is turning both ways, slow/fast forward, reverse, STOP, vertical VIEW, lift and turn again. Compare printed source/scene, requested steer/throttle and actual heading/pose movement. Separate raw acquisition, coordinate calibration, HUD ownership, cancellation fencing, collision-blocked movement and display cadence. A long manual campaign is unnecessary before this first useful result.

For the cave, add ascent/descent STOP, release without restart, fresh neutral resume and explicit override. Compare matching moving/stationary views and worker states; record acquisition gaps, queue drops, projection/service/yield time, completed display intervals, minimum heap and stack high-water. Physical measurements remain NOT RUN.

Living uses the 192-byte v4 journal and imports genuine 96/144/176-byte v1/v2/v3 records. Voxel VEX2 and cave CAV3 are separate 64-byte payloads. Keep full exports before compatibility downgrades that intentionally omit newer state.

## Independent recovery evidence

The hosted archives were downloaded and checked independently before the execution workspace went offline. Source reconstruction, actual embedded WASM, complete inventories, firmware/ELF binding and partition contents passed. The Voxel wrapper has 929 files including unchanged 798-file browser, 43-file standard firmware and 65-file cave contents plus owner evidence. It is 66,908,691 bytes, SHA-256 1455fcf04527af444ae5ac7e4945fa1f6546938a1f0a99a236a1acfc2e4733cb.

The original 008/010 App counterfactual, Living paired-projection study and post-ending save examination were recovered. The latter preserves 327 journals and ordinary traversal across all nine post-ending water configurations. It found no corresponding Living validator defect. The predecessor cache study does not establish a general moving-view speedup.

The first independent normal-page Firefox review crashed during a VIEW gesture on the shared execution host; compiler processes were also killed and the host later became unavailable. That sequence does not establish a product cause. The isolated hosted parent review reproduces the normal control sequence and captures actual output on Linux and Windows. Its source and selection are beside this index. Subsequent results, adverse evidence and successor selection are recorded in PARENT-RECOVERY.json.
