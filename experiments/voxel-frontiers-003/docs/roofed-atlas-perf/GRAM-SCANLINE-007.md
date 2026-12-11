# Roofed Atlas 007: conservative LCD readback

The [COM9 006 pass](COM9-STRIP-SPI-006.md) verified strip overlap but did not attempt 80 MHz. Its native RGB565 readback at 8 MHz in eight-row blocks was not exact even at stock 40 MHz writes. This revision borrows the physically qualified [VISI0NS scanline boundary](https://github.com/techrote/CYD-VISI0NS/blob/8a5cab55e814993361ba0aa3724746eacaa110a4/experiments/physical-envelope-001/src/retro_showcase_main.cpp#L490-L516): 4 MHz, one scanline per call and explicit native RGB565. It records mismatch counts and wall time writing full-screen test frames through the cave's existing DMA sink. A final reference is written and read again at 40 MHz before any 80 MHz lease. No renderer, touch bus, write clock default, save or game change.

Experimental `8` performs the comparison; `4` restores 40 MHz. Only an exact 40/80/40 comparison earns a volatile 90-second lease. This is not an optical scanout or moving touch test.
