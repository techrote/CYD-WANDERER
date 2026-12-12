# Source-pinned ESP32 build matrix

**Draft/HOLD. Thirteen isolated target apps compiled, linked and image-format validated. Physical boot and performance were not run. The mandatory bounded-wait gate remains unsatisfied.**

The app-only archives contain exactly one `.bin` each, with source/compiler receipts, ELF, map, selected linked disassembly, stack audit and licences. They contain no replacement bootloader, partition table, OTA selector or NVS image. Every app assumes the named classic ESP32 CYD profile, 4 MiB DIO flash, app0 at `0x10000` with `0x140000` bytes. A later operator must verify the real board and active-app/partition state.

All images request full native 320×240, 76,800 fresh samples, HUDless landscape, 40 MHz LCD and 240 MHz CPU. Their actual running clocks and runtime heap/stack remain unmeasured. A newly linked Reference/Scalar image is not the retained original app.

## Immutable inventory

The complete target/flags/protocol/source/ELF/archive identities are in [FINAL-DELIVERY-MANIFEST.json](evidence/FINAL-DELIVERY-MANIFEST.json). Manifest SHA-256: `3251eceee742a2a1d7b2f29784563d5abacc1ea72cd045f85610774e3581663c`. The parent separately rechecked all thirteen archives against Git, source flags, the embedded source fingerprint, ESP image checksums, app→ELF binding, native profiles, the strict protocol and the isolated-backend rule; see [parent-final-delivery-verification.json](evidence/parent-final-delivery-verification.json).

| PlatformIO target | Source | App bytes | App SHA-256 | Linked Session bytes |
| --- | --- | ---: | --- | ---: |
| `cyd-cavern-atlas-lab-empty` | [`657a3ad390a6`](https://github.com/techrote/CYD-WANDERER/commit/657a3ad390a6bc6463f3f8cbefd3db369e7b24c4) | 492,096 | `d826a1f218547e7b21bbb5220dd2834ef02127962ce05d941b0c99f5472b5d2f` | 28,352 |
| `cyd-cavern-atlas-lab-mesh` | [`f0a900e203e4`](https://github.com/techrote/CYD-WANDERER/commit/f0a900e203e4637c278364235f9fdef39a9852ea) | 505,680 | `b9b324db4d592ddcde6ef00031009cd887d75a7f7b5d3661b17466ae71d9aabb` | 80,672 |
| `cyd-cavern-atlas-lab-mesh-parallel` | [`f0a900e203e4`](https://github.com/techrote/CYD-WANDERER/commit/f0a900e203e4637c278364235f9fdef39a9852ea) | 506,624 | `259aface44fa30f99630ea5cfc8066d363af3448439e2e044d0cfa6b37f151eb` | 80,672 |
| `cyd-cavern-atlas-lab-reference` | [`ae5675796c34`](https://github.com/techrote/CYD-WANDERER/commit/ae5675796c3487be1a1ffaa837423f1087fa46f0) | 490,272 | `bb6ab6fefa314fb34063f2d502dc9fe3707ff0f199a106da8fe9ab70c708db53` | 28,340 |
| `cyd-cavern-atlas-lab-scalar` | [`ae5675796c34`](https://github.com/techrote/CYD-WANDERER/commit/ae5675796c3487be1a1ffaa837423f1087fa46f0) | 490,320 | `893f1ca8b88f567ed239058b098519e92c760d50d52539734b392fc043114844` | 28,340 |
| `cyd-cavern-crystal-run-lab-empty` | [`657a3ad390a6`](https://github.com/techrote/CYD-WANDERER/commit/657a3ad390a6bc6463f3f8cbefd3db369e7b24c4) | 476,512 | `d63b3fae0c5e54519e59bccba32dff44b2c42508c4d8eb423a6b7547c063c8d8` | 32,532 |
| `cyd-cavern-crystal-run-lab-mesh` | [`f0a900e203e4`](https://github.com/techrote/CYD-WANDERER/commit/f0a900e203e4637c278364235f9fdef39a9852ea) | 490,912 | `752fd1d408193d473d559186158e45d9098b8b3e8bcbf928c6544d0c970158a9` | 84,856 |
| `cyd-cavern-crystal-run-lab-mesh-parallel` | [`f0a900e203e4`](https://github.com/techrote/CYD-WANDERER/commit/f0a900e203e4637c278364235f9fdef39a9852ea) | 491,904 | `7d1af0e7dc58f9d300b9f1281d88c6162ca59296064923322bf1d721a5eef728` | 84,856 |
| `cyd-cavern-crystal-run-lab-reference` | [`ae5675796c34`](https://github.com/techrote/CYD-WANDERER/commit/ae5675796c3487be1a1ffaa837423f1087fa46f0) | 474,688 | `0966f0f1d8501c4be9b26b8fc302193a37bb4334ee4686f5de9ffdc421568103` | 32,520 |
| `cyd-cavern-crystal-run-lab-scalar` | [`ae5675796c34`](https://github.com/techrote/CYD-WANDERER/commit/ae5675796c3487be1a1ffaa837423f1087fa46f0) | 474,832 | `917f66a92f8e0d21d1b7b1be27480f109079ed1a01ad13f214e55c89f54d8114` | 32,520 |
| `cyd-cavern-crystal-run-wire` | [`e05334351503`](https://github.com/techrote/CYD-WANDERER/commit/e0533435150362255e721330062f19efa1e47e6b) | 476,912 | `83e069fcd42d4193705f83869de019a48ae375a2de896d8c774de7f698096ff1` | 33,544 |
| `cyd-cavern-nightwood-lab-empty` | [`657a3ad390a6`](https://github.com/techrote/CYD-WANDERER/commit/657a3ad390a6bc6463f3f8cbefd3db369e7b24c4) | 471,152 | `f9fa1aa98c60c3330cea2d79f4451d24964b323561a2f712da40c1ce293947ea` | 31,188 |
| `cyd-cavern-nightwood-lab-scalar` | [`ae5675796c34`](https://github.com/techrote/CYD-WANDERER/commit/ae5675796c3487be1a1ffaa837423f1087fa46f0) | 469,360 | `4edfcd5da18523e382c71064c0c6d25516ba601b4e7896c59a26cdcfd7ab9704` | 31,176 |

## Separate admitted packages

Each filename below names a separate app-only ZIP. The complete test kit keeps these independent; it is not one firmware containing all experimental backends.

- `Roofed-Lab001-Crystal-Run-Empty-Prefix-40MHz-APP-ONLY.zip`
- `Roofed-Lab001-Crystal-Run-Mesh-Joined-40MHz-APP-ONLY.zip`
- `Roofed-Lab001-Crystal-Run-Mesh-Serial-40MHz-APP-ONLY.zip`
- `Roofed-Lab001-Crystal-Run-Reference-40MHz-APP-ONLY.zip`
- `Roofed-Lab001-Crystal-Run-Scalar-40MHz-APP-ONLY.zip`
- `Roofed-Lab001-Crystal-Run-Wire-Palette-40MHz-APP-ONLY.zip`
- `Roofed-Lab001-Plain-Longwood-Empty-Prefix-40MHz-APP-ONLY.zip`
- `Roofed-Lab001-Plain-Longwood-Scalar-40MHz-APP-ONLY.zip`
- `Roofed-Lab001-Roofed-Atlas-Empty-Prefix-40MHz-APP-ONLY.zip`
- `Roofed-Lab001-Roofed-Atlas-Mesh-Joined-40MHz-APP-ONLY.zip`
- `Roofed-Lab001-Roofed-Atlas-Mesh-Serial-40MHz-APP-ONLY.zip`
- `Roofed-Lab001-Roofed-Atlas-Reference-40MHz-APP-ONLY.zip`
- `Roofed-Lab001-Roofed-Atlas-Scalar-40MHz-APP-ONLY.zip`

## Retained failure and unbuilt profiles

The large plain Longwood mesh linked successfully, but its Cavern storage is 144,848 bytes, exceeding the predeclared lab mesh budget of 98,304 bytes by 46,544 bytes. Session is 144,952 bytes; explicit game/DMA/stacks payload is 167,480 bytes. Its image format validates, but post-link admission rejects it and no owner app ZIP is issued. This is not an observed allocation or physical-boot failure. The exact runnable host comparison and rejected target receipt are retained.

The 96 KiB lab mesh budget is distinct from the ordinary renderer’s 32 KiB Longwood and 28 KiB Atlas mode budgets, and is not a measured hardware heap ceiling.

Atlas and plain Longwood wire-palette target packages were not built. Their host wire parity and conversion timing are separate evidence; only Crystal has the optional wire target package in this delivery.

## Matching and rollback

Use [OWNER-EVALUATION.md](OWNER-EVALUATION.md) to match serial versus joined projection, row conversion, HUD, scene, save, camera, lighting and draw range. Keep the original rollback app SHA-256 `a02114f434c0633997f4d128970c7a819d7012ba57fdff1765c734e5fb373e56` distinct from the physically compared scalar app `81a6155bca928dd27bdad1b6d58dd1efcf69da56780d17e37082d927785e93b0` and from every new app above.

Runtime internal/DMA minimum heap, largest block, stack high-water, actual present cadence, optical scanout and input-to-photon are NOT MEASURED. Host parser and ownership tests do not supply those values. No hardware access, flash, merge or promotion occurred.
