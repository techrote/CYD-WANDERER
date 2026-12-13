# COM13 hardware A/B · portrait viewport lab

[Exact source](https://github.com/techrote/CYD-WANDERER/commit/dd9f13614e00ec68b15eb2ee51a1b50c7516fe66) · [firmware and build identity](build.json) · [flash/readback](COM13-flash.json) · [66 telemetry samples](COM13-modes.json) · [bench script](bench.py).

COM13 classic ESP32 CYD at 80 MHz LCD SPI, same stationary spawn (4.5, 1, 4.5; heading 1.5708; pitch 0; speed 0), same sources and fixed 220-pixel focal length. Three samples per arm, with 180-native repeated at end. Rates are reciprocal median completed-present intervals. Fields report **fields/s**, not full-screen updates (individual pixels refresh at half that cadence). Adaptive active status uses a synthetic input-demand guard without changing camera. No optical measurement or user motion at benchmark time.

| Mode | 240×180 | 240×160 | 240×120 |
|---|---:|---:|---:|
| native | 5.00 | 5.35 | 6.41 |
| adaptive-active | — | 10.88 | 12.04 |
| corners-active | — | 5.50 | 6.41 |
| field1 | 7.05 | 7.36 | 8.17 |
| field2 | 7.97 | 8.54 | 9.61 |
| field4 | — | 9.69 | 11.16 |
| fixed-half | — | 11.52 | 12.50 |
| fixed-third | — | 17.54 | 17.83 |
| fixed-quarter | — | 22.22 | 21.72 |

At 240×160, Field 1/2/4 used 120/60/30 windows and the same 38,400 panel pixels per field; 160 Adaptive used wholly coherent half-resolution updates during synthetic activity. The 240×120 fixed quarter actually measured slightly slower than 240×160 in this sparse sample. We don't claim that difference is repeatable. The user had already found Field 1 attractive moving straight and strongly temporal when turning, and Field 4 too blocky. These stationary rates cannot say whether Field 2 improves subjective turning quality.

Same-firmware drop from 180 to 120 cut grid steps around 28% and increased native present rate around 27%; preserving horizontal scale and focal length crops some cheap vertical edge rays, as host equality and step evidence show. Native at 180 on COM13 was close to both early results, not evidence that the config switches introduced the earlier cross-board delta. All 66 samples show zero reported queue drops and field failures.

An initial 230400-baud write stopped at 18% (serial link lost). Recovery held the serial connection open, used 115200 baud and verified full app image at 0x10000 including independent MD5 and byte-identical pre-app protected readbacks. COM14 not accessed or reflashed.
