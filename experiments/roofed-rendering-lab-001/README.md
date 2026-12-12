# Roofed Rendering Alternatives and Performance Lab 001

**Draft/HOLD. Cloud source work only. No board, DevRig, flash, merge or promotion.**

The research base is the exact Crystal Run 023 scalar source
`1e579c617395fd44cb869ee819696d10527cc40b`, parent
`5f83fdabb79e1142f156914df3a00e0077501f34`. Each contender has an independent
branch and firmware target. The report branch collects the contract and evidence;
it does not make every experimental backend part of one firmware.

| Lane | Hypothesis | Classification before testing |
| --- | --- | --- |
| A | Conservative empty-region traversal removes actual cell work | Exact only after full output and first-hit comparison |
| B | Explicit surfaces and strip depth remove volume traversal | Different numerical rasterization; differences measured, never presumed exact |
| C | Bounded display ownership scheduling makes useful overlap | Exact presentation order required; transport timing needs hardware |

Read [BENCHMARK-CONTRACT.md](BENCHMARK-CONTRACT.md) before comparing results.
The existing scalar DDA's much larger host gain did not transfer to the board:
the authenticated prior hard-H projection medians are 435.140 and 418.676 ms,
with distinct limitations in the physical sampling. The lab must not convert
desktop ratios into ESP32 FPS.

## Starting checkpoints

- `shared/workloads.hpp`: deterministic host scenes and inputs, including real
  gameplay paths and separate synthetic adversarial fixtures.
- `tools/authenticate_baselines.py`: source, receipt, app and historical raw
  timing verification using pinned Git objects.
- Lane-specific buildable checkpoints and their raw evidence are recorded in
  their own directories. Firmware source receipts identify exactly what built.

`CAVERN_LAB_NATIVE` exposes the existing native raster to non-Crystal scenes for
fair Nightwood/Atlas comparisons. It changes no ordinary target and is applied to
both reference and contender in that comparison. Newly built lab controls are
not the historically flashed rollback binary.
