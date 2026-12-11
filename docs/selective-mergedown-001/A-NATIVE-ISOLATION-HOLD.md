# Native012 image isolation: HOLD

**Source:** `38d90e7ac1bfb149c77f94e0fc65c147fb64da58`, tree `324b217bfb0af8ada7effcba2d9a454e6ddd99a0`. **PHYSICAL NOT RUN by this mission.**

The complete native012 patch is Git blob `49913595b952365f32fffdd8977f57bdcc621ce2`, file SHA-256 `932ac94d53aaaf6751560b16578cae469ba3e5e4d02adf9ddf893d8bc8531d1a`. It applies to historical VISI0NS donor `8a5cab55e814993361ba0aa3724746eacaa110a4`. No original effect source or historical patch is modified here.

## Observed evidence

Specialist C inspected the actual native012 ELF with SHA-256 `4117e4ec0cc7e9df8203d369d94331d14ee8dd9d3b71d114ebdcfedb3c938781` from authenticated evaluator artifact 16471579701. It contains actual function symbols `makePlasma` at `0x400dd3b8`, `makeSpectral` at `0x400dddb8`, and `makeWarp` at `0x400de4e8`, with renderer functions at `0x400dc9ec`, `0x400dd538`, and `0x400dddf8`. These are evidence of linked code; they are not inferred from descriptive strings.

Independent patch inspection confirms that `[env:cyd-wanderer]` only extends `env:cyd` and adds `VISIONS_WANDERER=1`. The complete patch does not change the scene registry or add an isolating build source filter. `App::selectTravel` confines ordinary travel selection to three underlying renderers across four routes: `voxelworld` Amber Rift, `canopy` Forest, `stormglass-v2b` Squall, and `voxelworld` City. The native patch also adds a bounded `fx` serial command while leaving the broader inherited command handler in place.

Therefore ordinary four-route selection is established, but exclusion of unrelated linked renderers is not. No claim is made that Plasma, Spectral or Warp can or cannot be selected through every inherited diagnostic path. The original donor's full registry and command handler are absent from the native evaluator's source package; the patch alone cannot prove their complete reachability.

## Narrow follow-up needed

Keep original native012 and native008 packages unchanged. Recover the authenticated original donor source from an approved preserved package before changing a target. Build a separate native-only target with an explicit registry whitelist for the three underlying travel renderers, preserve all four route indices and default configurations, and restrict only inherited nontravel scene-selection surfaces in that target. Keep original effect implementations and stock builds unchanged.

Qualify against the original native012 image: actual linked symbols and map must exclude unrelated renderer factories and bodies; all four route rendering outputs must compare exactly at matched ordinary-input states; fine-steering, single-contact ownership, focus/BOOT/HUD/modal transitions, stock-reference selection for supported scenes, and no-reset transfers must pass. Record flash/static RAM differences and unchanged display/DMA/worker contracts from actual linked output. Re-evaluate whether inherited diagnostics still require broader registry data before deleting any code.

This is not a blanket renderer removal or permission to modify a sibling repository. The current mission's shared topic cannot clear native image isolation solely from a successful historical firmware build. Native012 remains independently available and **HOLD** for this particular gate.
