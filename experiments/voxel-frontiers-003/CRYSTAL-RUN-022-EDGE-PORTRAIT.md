# Crystal Run 022 · motion edges and portrait

This isolated evaluator preserves the cave, 12 cells/s maximum and older raster controls. Boots in normal landscape. At 115200 baud:

- **T** keeps the clean 160×60 render and traces a bounded number of extra rays at exact LCD-pixel coordinates along nearby material or depth discontinuities. There is no retained previous image. The renderer limits work to eight extra rays per physical row (1,920 per present). The lookahead witness and sharp pixel strip reuse the idle half of the indexed image arena. This is a selective-refinement experiment, not a GPU coverage buffer.
- **Y** is adaptive native plus motion edges: 320×240 at rest, then T while touching/moving. **P** is the prior adaptive control with clean half-height in motion. **L** is always clean half-height, **N** is strict native, **O** returns to full landscape. The 80 MHz lease remains controlled by **8** (guarded probe) and **4** (40 MHz).
- **U** is portrait. Turn the device counterclockwise. The actual LCD is 240×320 in that orientation: a 240×240 game view and 240×80 control panel. The square has a 120×60 sampled raster and an independent square field of view. Drag in the square; use Menu, Range, Stop, Down and Up below it. The bottom-right value is cruise speed; change it through the menu. The panel's menu includes Resume, Return, Reset, Cruise, Level and Help. Portrait is entirely opt-in and does not change the physical LCD driver's layout.
- **?** reports the actual raster, separate conversion and projection timing, native input mode and number of edge rays.

[Host comparison](evidence/crystal-run-022/field-comparison.jpg): plain half-height (left), selective edge refinement (middle), and portrait (right). At view H the edge mode traced 1,716 rays and changed 836 pixels, all matching the exact native RGB565 reference. Ray steps 158,364 → 188,998 (about 19% more than clean half-height, about 15% of full native). Both 4- and 8-row schedules agree. The host panel test validates 240×240 + 240×80 placement, mapped drag, STOP and portrait pause/resume. It does not establish panel timing, performance in motion or subjective readability. Keep 021 as rollback.

Build from this directory with `pio run -e cyd-cavern-crystal-run`.
