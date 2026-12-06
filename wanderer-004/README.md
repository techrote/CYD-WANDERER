# Wanderer 004: BOOT opens the stock controls

Supersedes 003. Apply the [complete patch](stock-controls-menu-and-transfer.patch) to a separate [VISI0NS 8a5cab55 checkout](https://github.com/techrote/CYD-VISI0NS/tree/8a5cab55e814993361ba0aa3724746eacaa110a4), not on top of the 003 patch. Build `pio run -e cyd-wanderer`. Retains all [003 control and route semantics](../wanderer-003/README.md).

- Press BOOT by itself after boot to open or close the existing VISI0NS menu. No touchscreen area is reserved while travelling.
- When the menu is open, its stock touch controls are active and the Wanderer steering/reverse input is disconnected. Changing mode clears the held steering and uses the existing physical release fence. A stock menu scene selection retains the correct policy for the new scene.
- Hold BOOT during RESET only when deliberately entering the ESP32 flashing bootloader.

Host witness passed both original entrance pixel checks, fixed-rate steering/reverse, reciprocal transfers, and menu isolation (travel top-left does not select a scene; menu center interaction does not reverse; stock menu still selects a scene). Original renderer and display transport are unchanged. ESP32 built 694048 bytes, SHA-256 `acdfe29037cba13f0bc3ce37b749b6a4cda86c25dba7590cfda21e2a550cb45d`. COM14 hardware qualification pending.
