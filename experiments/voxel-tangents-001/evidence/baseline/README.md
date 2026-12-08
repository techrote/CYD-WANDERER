# Preserved original baseline witness

`wanderer-004.log` records the first successful intake reproduction.
`reproduced-receipt.json`, `reproduced-compile.log` and
`reproduced-witness.log` record a second fresh, source-bound reproduction using
`tools/qualify_baseline.py`.

The script reads exact CYD-VISI0NS commit
`8a5cab55e814993361ba0aa3724746eacaa110a4`, tree
`a62b742774930d1bab8452b8bf31e7031a1d53cd`, exports only source/configuration
into a disposable directory outside all checkouts, applies the original complete
004 patch and compiles the original unchanged host witness. It records every
patched input hash, compiler command, executable hash and log hashes. Donor HEAD
and tracked state are compared before and after and remain unchanged.

```sh
python tools/qualify_baseline.py --donor /path/to/CYD-VISI0NS --output build/baseline-004
```

Use a new/empty output directory; existing evidence is never overwritten.
The witness passed two pixel-identical stock entrances, fixed-rate travel,
steering, one-shot reverse, reciprocal transfers, App loader generations, stock
menu isolation and the unchanged 101,376-byte arena. It is a host correctness
witness, not a physical display/touch or stock-firmware timing measurement.
No new tangent is promoted to that baseline.
