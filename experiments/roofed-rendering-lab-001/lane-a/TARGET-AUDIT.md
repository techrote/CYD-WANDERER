# Exact prefix: observations from the linked ESP32 image

This is an instruction and storage audit, **not a cycle benchmark or physical stack measurement**. The initial detailed Crystal instruction comparison uses published exact source `9b576bd160cd76a6a568f91f8de256a6fcaf7e19` and matched scalar control `689b75ba2a1034735936ccde9af9e76db962bdee` with the installed Xtensa GCC 8.4 toolchain. Both use `-O2 -fno-fast-math -ffp-contract=off`. The complete compiler/SDK/library receipt and ELF/map are in the app-only packages; [target-observations.json](evidence/target-observations.json) records the selected facts and source/ELF hashes.

That initial exact Crystal image is 476,512 bytes, SHA-256 `5dc3ff629d76b7f806e06a7a7cea4e3e4d54fa8d26dc04c08402c197525c41d9`. Its ELF is `dd6e27cdf0bf70fdd89da143c93cdf814e2a6d1bd04e0d741a56f179ee7835f8`. The scalar control app is 474,832 bytes; its ELF is `8c51132585fd488e72e28ca4ffbcccb3408b4e2362fcd9e3212ca99f3f3069c2`. These newly built apps have their own identities and are not the historical physically flashed binaries.

## What the prefix actually executes

The initial qualified exact `rayPrepared` starts at `0x400da548`. Its three repeated-add loops appear at `0x400da6dd`, `0x400da6fc` and `0x400da71c`. Each loop iteration contains the same five instruction kinds:

```asm
lsi     f5, a1, 76       # reload the original axis delta from this stack frame
addi.n  a2, a2, 1        # count one logical event
add.s   f1, f1, f5       # the original separate binary32 addition
olt.s   b0, f1, f3       # compare with conservative interior stop
bt      b0, loop         # repeat while still inside
```

Register numbers and stack offsets differ by axis. The quoted X block is the exact instruction sequence in [exact-crystal-ray-prepared.asm](evidence/exact-crystal-ray-prepared.asm). The loop does **not** replace repeated addition with multiplication. Its delta reload is real; the source-level counter “zero floating additions removed” is consistent with the linked program.

The ordinary empty-cell suffix retains axis selection, range and cell-bound checks, cell/index updates, an occupied-column `l16ui` and a bit-test branch. For example, the exact suffix's occupancy read is at `0x400da7bf`; its scalar control counterpart is visible in [control-crystal-scalar-ray-prepared.asm](evidence/control-crystal-scalar-ray-prepared.asm). A certified prefix avoids that occupancy test and the other scalar event machinery. Empty cells did not call expensive shaped intersection in the control, so there is no claim that the accelerator removes shaped intersections or shading. Both compiled versions retain horizontal reciprocal calls to `__divsf3`; the prefix also does not remove those. The actual linked libgcc helper uses Xtensa FPU instructions, including `div0.s`, `maddn.s` and `divn.s`. It is neither a single divide instruction nor wholly software floating point. Static call-site counts are not dynamic call counts or cycles.

Before the loops, the candidate loads integer prism bounds, forms three conservative exit estimates, takes a minimum, subtracts the safety margin and clips the stop to range. After the loops, it reconstructs cell/index/count state. These costs occur for enabled rays even when a particular ray skips little. A disabled frame still pays the certificate/profitability setup and compiled diagnostic overhead. The observed instruction counts below include all code paths; subtracting the counts would **not** give an executed instruction saving per ray.

## Linked function sizes and entry frames

| Function | Scalar linked bytes | Exact linked bytes | Scalar entry frame | Exact entry frame |
|---|---:|---:|---:|---:|
| `rayPrepared` | 1,101 | 1,453 | 192 B | 192 B |
| `startProjection` | 1,067 | 2,030 | 160 B | 320 B |
| `projectThrough` | Supplementary stack record | Supplementary stack record | 208 B | 240 B |
| Row worker lambda | Supplementary stack record | Supplementary stack record | 288 B | 288 B |
| Row worker trampoline | Supplementary stack record | Supplementary stack record | 32 B | 32 B |
| `shapedRay` | 1,189 | 1,189 | 128 B | 128 B |

`rayPrepared` contains 395 versus 526 static instructions, 71 versus 90 stack-relative loads, and 64 versus 68 stack-relative stores. Those loads/stores include local variables and outgoing arguments; they are not all register spills, and they are not dynamic per-ray counts. The increased function footprint and frame-setup work are real resource costs. Cache behavior and exact dynamic traffic remain unmeasured.

The entry frames are not additive across mutually exclusive paths. Indirect worker and library calls prevent a complete stack-high-water guarantee from these entries alone. The task configurations reserve 4,096 bytes for the worker and 8,192 for the loop; actual unused margins require a later physical run.

## Actual target layouts

| Type | Scalar ESP32 | Exact ESP32 | Difference |
|---|---:|---:|---:|
| `RayOrigin` | 40 B | 68 B | +28 B |
| `Projection` | 128 B | 156 B | +28 B |
| `Cavern` | 32,420 B | 32,432 B | +12 B |
| `Session` | 32,520 B | 32,532 B | +12 B |
| `RayHit` | 20 B | 20 B | 0 B; the new byte uses padding |

The extra row counters occupy 32 bytes in an eight-row batch and are reduced only after the existing join. The certificate uses no dynamic allocation and no second scene/frame image. Host layout is different: Projection grows 144→176 B and Session 32,536→32,544 B because pointer size and padding differ. [host-sizes.json](evidence/host-sizes.json) records those measurements separately.

For the exact Crystal image, static DRAM is 25,520 bytes and linked IRAM sections total 62,803 bytes. The explicit game, two DMA strips and configured task-stack payload is 55,060 bytes. These are compiled payloads, not measured free heap. Driver objects, RTOS control blocks, allocator metadata and runtime maxima are additional. Free/minimum internal and DMA heap, largest block, real stack margins and physical completion cadence are unmeasured.

## Final compatibility successor and scene packages

Final runtime source `657a3ad390a6bc6463f3f8cbefd3db369e7b24c4` adds nine explicit lambda return types required by the installed GCC 8.4 compiler for Atlas/plain Longwood. All three complete strict GCC 14 host executables remain byte-identical after that source-only annotation change. Each ESP32 package was rebuilt from the clean public final source; its embedded provenance changes its application hash even when hot-path size is unchanged. The final Crystal `rayPrepared` is still 1,453 linked bytes with a 192-byte entry, `startProjection` is 2,030/320 and `projectThrough` is 384/240.

| Final exact target | App bytes | App SHA-256 | Target Session | Explicit game/DMA/configured-stack payload |
|---|---:|---|---:|---:|
| Crystal Run | 476,512 | `d63b3fae0c5e54519e59bccba32dff44b2c42508c4d8eb423a6b7547c063c8d8` | 32,532 B | 55,060 B |
| Roofed Atlas | 492,096 | `d826a1f218547e7b21bbb5220dd2834ef02127962ce05d941b0c99f5472b5d2f` | 28,352 B | 50,880 B |
| Plain Longwood | 471,152 | `f9fa1aa98c60c3330cea2d79f4451d24964b323561a2f712da40c1ce293947ea` | 31,188 B | 53,716 B |

All use a 68-byte RayOrigin and 156-byte Projection. Atlas/plain Longwood RayHit is 16 bytes because their build lacks the Crystal shape diagnostic fields; it is 20 bytes in Crystal. These are different compile-time scene configurations, not a single firmware containing every backend. Matching scalar target packages use final common control source `ae5675796c3487be1a1ffaa837423f1087fa46f0`; each full commit, tree, source inventory and exact compiler command is retained in its delivery receipt. The final audit also identifies the actual linked GCC `$isra` row callback, in addition to the correct 288-byte supplementary stack record.

| Final matched scalar application | App bytes | App SHA-256 |
|---|---:|---|
| Crystal Run scalar | 474,832 | `917f66a92f8e0d21d1b7b1be27480f109079ed1a01ad13f214e55c89f54d8114` |
| Roofed Atlas scalar | 490,320 | `893f1ca8b88f567ed239058b098519e92c760d50d52539734b392fc043114844` |
| Plain Longwood scalar | 469,360 | `4edfcd5da18523e382c71064c0c6d25516ba601b4e7896c59a26cdcfd7ab9704` |

The prefix adds 1,680/1,776/1,792 app bytes respectively. Session and the explicit game/DMA/configured-stack payload each grow 12 bytes in every scene. Static DRAM remains 25,520 bytes for Crystal, 25,488 for Atlas and 25,480 for plain Longwood; linked IRAM remains 62,803 bytes for all six images. These are source-specific linker measurements, not a runtime heap admission guarantee.

Atlas `rayPrepared` grows 599→836 linked bytes while retaining a 176-byte entry frame; its `startProjection` grows 1,110→2,088 bytes and 176→320 entry bytes. Plain Longwood `rayPrepared` grows 723→1,062 bytes while retaining a 112-byte entry frame; its `startProjection` grows 1,035→2,002 bytes and 160→320 entry bytes. The different function bodies are another reason to keep the per-scene host result separate and avoid extrapolating Crystal's timing to Atlas or Nightwood.

## HOLD boundary

The compiled image is a classic ESP32 DIO40/4 MiB application, app0 offset `0x10000`, maximum app0 size `0x140000`. It is not a bootloader/partition/NVS replacement. Physical boot has not been attempted.

The inherited foreground worker joins and internal LCD/touch waits remain unbounded. The lab's bounded-hang recovery requirement is therefore **not satisfied**. The prefix adds no waits and the host ownership tests pass, but that does not qualify peripheral hangs. No timeout-return, task abort or hidden reset was added. The package remains Draft/HOLD alongside the unchanged CRY1/CAV3 issue.
