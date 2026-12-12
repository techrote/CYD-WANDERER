# Roofed Atlas · 240×200 native portrait

Separate owner demonstrator. Firmware was built from [`aa8b04593ff4a221653b8c3a6d23a1b0589e7714`](https://github.com/techrote/CYD-WANDERER/commit/aa8b04593ff4a221653b8c3a6d23a1b0589e7714); tree `61a57564b45d0b7828b7a89eec6d8e7fc7358a61`, source fingerprint `6086b22d02f7f6ab78bd82e67888ca71d990664d3aad8feea93f4e429c367c4b`, app SHA-256 `5faedcbb7a6b3884bc1fa97576e76280c1224867f9710fc6c8157cb3d14f2604`. Build from that revision: `cd experiments/voxel-frontiers-003 && pio run -e cyd-roofed-portrait-240x200`. Native panel orientation is presented via the known rotated coordinates. The viewport always traces 48,000 distinct samples in realtime. The remaining 120 panel rows hold the controls. No upscaling, cached gameplay images or lower-resolution motion fallback. Roofed Atlas's real volume, materials and traversal retain the Lab 002 foundation.

- Right panel: drag from wherever you touch; horizontal steers, vertical drives forward/back. Left LOOK slider sets pitch. Tap LOCK/FREE at its foot to switch between latching and return-to-level. Tap the view to open/close the panel menu; INSPECT operates Atlas fixtures/actions; physical BOOT toggles control art.
- Default range is 24, with 18 and 48 in the menu. Uses dual-core projection, exact prepared-ray and certified empty-prefix work, per-portrait-axis Y cache retained in otherwise unused indexed-image space, level-only X/Z setup reuse, buffered DMA and the known experimental 80 MHz write clock (UART `4` selects 40 MHz, `8` restores 80). User saves are deliberately not opened/changed by demo.
- [Host witness](portrait-witness.cpp): six distinct test states (level, pitched, moving, stationary, open menu, resumed) rendered all 48,000 samples. On GCC, the cached and per-ray portrait implementation printed byte-identical RGB/UI digests and ray-step counts. It additionally exercises latch, momentary release, moving gestures crossing control boundaries without opening the menu, touch-error fencing and the menu range. Source-matched firmware compiled successfully on the DevRig; this host test does not measure target FPS or prove panel/touch hardware.

## Reproduce host witness

Compile from the firmware's `experiments/voxel-frontiers-003` directory with the [witness](portrait-witness.cpp) copied to scratch:

```sh
flags='-std=c++17 -O2 -fno-fast-math -ffp-contract=off -I. -Icavern -Ivendor/visions/include -DCAVERN_SCALAR_DDA=1 -DCAVERN_EMPTY_BRICKS=1 -DCAVERN_LAB_NATIVE=1 -DCAVERN_PORTRAIT_DEMO=1 -DCAVERN_LAB_MIXED_DDA=1 -DCAVERN_LAB_AXIS_SHADE=1 -DCAVERN_LAB_CORNER_STRIDE=1 -DCAVERN_LAB_SHARED_Y=1 -DCAVERN_LAB_FAST_Y=1 -DCAVERN_LAB_NATIVE_U_TABLE=1 -DCAVERN_LAB_XZ_CACHE=1'
g++ $flags /tmp/portrait-witness.cpp cavern/cavern.cpp -o /tmp/portrait-cache
sed 's/const bool demoNative=f.raster_==Raster::PortraitNative;/const bool demoNative=false;/' cavern/cavern.cpp >/tmp/portrait-per-ray.cpp
g++ $flags /tmp/portrait-witness.cpp /tmp/portrait-per-ray.cpp -o /tmp/portrait-per-ray
/tmp/portrait-cache >/tmp/cache.txt
/tmp/portrait-per-ray >/tmp/per-ray.txt
cmp /tmp/cache.txt /tmp/per-ray.txt
```

The witness output is [retained](with-cache.txt). Physical validation and user review are separate from this host receipt.
