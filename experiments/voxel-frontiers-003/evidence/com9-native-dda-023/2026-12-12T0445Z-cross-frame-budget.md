# Crystal Run 023 · cross-frame first-strip budget

04:45 UTC parent lane · **Do not prioritize a cross-frame DMA rewrite at the current strict-native H pose.** Model and source audit only, not a new measured COM9 result. [Exact scalar DDA](https://github.com/techrote/CYD-WANDERER/commit/1e579c617395fd44cb869ee819696d10527cc40b) already prepares the next 8-row strip before waiting on the previous DMA via `StripProjection`; projection and conversion never touch borrowed previous-buffer memory. This budget tests the additional proposal of carrying only the **last** DMA across the frame boundary. It does not mislabel existing within-frame strip overlap as a new feature.

[COM9 H/64 stationary capture](https://github.com/techrote/CYD-WANDERER/blob/e9c9f45b07d10bc32d5d0d95e6067de0f0896fdd/experiments/voxel-frontiers-003/evidence/com9-native-dda-023/2026-12-12T0245Z/COM9.md): medians 418.676 ms projection, 6.315 ms conversion, 4.680 ms submit, **1.572 ms aggregate explicit DMA wait**, 434.920 ms completion interval. The model assumes 30 equal compute strips, 156 µs CPU submission per strip, wire for each full 320×8×16-bit strip, one outstanding DMA and exact alternating two buffers. Process 120 synthetic frames. Time origin and fill/drain excluded consistently for steady comparisons. This does not simulate panel/OS overhead, command gaps, real heterogeneous rows or actual touches.

| SPI MHz | Synthetic total CPU projection + conversion ms | Frame-drain model ms | Cross-frame carry model ms | Saved ms |
|---:|---:|---:|---:|---:|
| 40 | 424.991 | 430.695 | 429.671 | 1.024 |
| 40 | 55.000 | 60.704 | 59.680 | 1.024 |
| 40 | 18.000 | 36.000 | 35.400 | 0.600 |
| 80 | 424.991 | 430.183 | 429.671 | 0.512 |
| 80 | 55.000 | 60.192 | 59.680 | 0.512 |
| 80 | 18.000 | 23.192 | 22.680 | 0.512 |

The baseline model gives 430.695 ms at 40 MHz vs observed 434.920 ms; it is an explanatory approximation, not calibration. In this single-outstanding-strip model the 40 MHz wire time of the last strip is only 1.024 ms, and actual aggregate wait time was 1.572 ms across all strips. There is little available at measured H/64 even under a perfect last-strip handoff. A faster renderer or a measured transfer-bound mode can motivate revisiting it. Claims of large gains from faster SPI on this native pose must explain which CPU work changed.

**Safety and integrity:** carry-over requires LCD frame/end semantics compatible with a still-borrowed RGB565 buffer and an immutable next-frame pose snapshot; never reconfigure, poll a competing SPI device, or update palette in that interval. If the last buffer or next projection fence fails, drain and fall back to the existing ownership path. Latest input, HUDless mode and temporal consistency are important; precomputing the next pose's first strip speculatively may delay touch or introduce visible state discontinuity. This was not implemented or flashed. Next: use an alternate renderer or exact conservative traversal to cut compute before optimizing last-strip tail, and separately rerun input service metrics at motion. No owner action needed.

```python
def replay(n=30, p=424991/30, submit=4680/30, spi_mhz=40, frames=120, cross=False):
    # Identical synthetic projection+conversion p on every strip.
    wire=(320*8*16)/spi_mhz
    now=dma_until=0.
    ages=[0.,0.]
    ends=[]
    for f in range(frames):
        for s in range(n):
            k=(f*n+s)%2
            assert now>=ages[k], (f,s,k)
            now+=p
            now=max(now,dma_until)
            now+=submit
            ages[k]=dma_until=now+wire
        ends.append(dma_until)
        if not cross:
            now=dma_until
    return (ends[-1]-ends[0])/(frames-1)

for speed in (40,80):
    for p in (424991/30, 55_000/30, 18_000/30):
        a=replay(p=p,spi_mhz=speed)
        b=replay(p=p,spi_mhz=speed,cross=True)
        print(f"{speed},{p:.3f},{a:.3f},{b:.3f},{a-b:.3f}")
# An immediate use of the pending slot fails the same admission predicate.
assert not (0.0 >= (320*8*16)/40)

```
