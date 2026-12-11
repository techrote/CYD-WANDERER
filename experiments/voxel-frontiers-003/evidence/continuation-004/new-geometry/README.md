# Current-volume incremental ray comparison

This independent experiment uses exact candidate efa7d68ee2dde41837fb2c6aecfd4b0171763906
(tree e35cfe854fb0795eee37aefe129482c12e6c750e) with the complete default Crown Return
volume in both separately compiled implementations. The reference changes only
rayPrepared to the authenticated final003 e4c1ebc0 implementation, apart from
separate namespaces/include paths. This is an explicit method counterfactual,
not a claim that the complete reference is original003 source.

All 8,148 frames / 625,766,400 RGB565 pixels / 18,808 ordinary ticks / 488,880
service callbacks matched. The 2,716 ABBA/BAAB paired trials had median ratio
0.8815147082, p05 0.7729692210, p95 1.0393252640 and 226 slower candidate pairs.
Raw observations and route-specific distributions remain in trials.csv and
summary.json. Host load was recorded; no ESP32 timing or physical input result
is inferred. Both modes occupy 25,932 bytes. Pan groups 3..5 follow the three
ordinary completed routes; route2 is Crown Return.

Reproduce from this directory with:

```sh
g++ -std=c++17 -O2 -Wall -Wextra -fno-fast-math -ffp-contract=off compare.cpp reference/cavern.cpp candidate/cavern.cpp -o compare
./compare rerun-trials.csv > rerun-result.json 2> rerun.log
```

MANIFEST.json is the original experiment inventory, including the original
60,048-byte host executable hash. That generated executable is not committed;
its complete inputs, compiler identity, flags and original results are retained.
No source/UI/gameplay change was made for the experiment. It is separate from
the workflow's fixed retained003 geometry comparison and its original reference.
