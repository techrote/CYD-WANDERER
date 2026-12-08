#!/usr/bin/env python3
"""Exercise the real offline C++/WASM evaluator in Firefox or Chromium.

No JavaScript game simulation or direct position/progress mutation is used.
Manual-clock tests send ordinary routed keyboard/pointer events or replay the
same post-routing Input contract used by native witnesses and firmware ticks.
"""
from __future__ import annotations

import argparse
import base64
import csv
import hashlib
import importlib.metadata
import json
import sys
import time
import traceback
from pathlib import Path

from playwright.sync_api import sync_playwright

ROOT = Path(__file__).resolve().parents[1]


def sha256(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def require(value, message):
    if not value:
        raise AssertionError(message)


def arguments():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--browser", choices=["firefox", "chromium"], default="firefox")
    parser.add_argument("--executable", type=Path)
    parser.add_argument("--web-dir", type=Path, default=ROOT / "build/web")
    parser.add_argument("--output", type=Path)
    parser.add_argument("--flight-traces", type=Path, default=ROOT / "aviator/evidence")
    parser.add_argument("--sideworld-traces", type=Path, default=ROOT / "sideworld/evidence")
    parser.add_argument("--isometric-trace", type=Path, default=ROOT / "isometric/evidence/route-input-trace.jsonl")
    parser.add_argument("--allow-stale-source", action="store_true", help="Development only; report remains preliminary")
    parser.add_argument("--skip-playthroughs", action="store_true", help="UI smoke only; never a complete qualification")
    return parser.parse_args()


class BrowserQualification:
    def __init__(self, args):
        self.args = args
        self.web = args.web_dir.resolve()
        self.output = (args.output or ROOT / ("build/browser-" + args.browser)).resolve()
        self.output.mkdir(parents=True, exist_ok=True)
        self.report = {
            "format": 1,
            "utc_start": time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime()),
            "browser": args.browser,
            "playwright_version": importlib.metadata.version("playwright"),
            "test_script_sha256": sha256(Path(__file__).resolve()),
            "executable": str(args.executable) if args.executable else "Playwright-managed runtime",
            "web_dir": str(self.web),
            "http_requests": [],
            "page_errors": [],
            "console_errors": [],
            "checks": [],
            "playthroughs": [],
            "captures": {},
            "all_passed": False,
            "physical_hardware": "NOT EXECUTED",
        }
        self.page = None
        self.start_hashes = {}

    def check(self, name, details=None):
        self.report["checks"].append({"name": name, "passed": True, "details": details})
        print("PASS " + name, flush=True)

    def stage(self, method):
        try:
            method()
        except Exception:
            # Preserve the failing browser while its Playwright connection is
            # still alive; the outer context manager closes it on propagation.
            self.report["failed_stage"] = method.__name__
            try:
                self.report["failure_status"] = self.status()
                self.page.screenshot(path=str(self.output / "failure-page.png"), full_page=True)
            except Exception:
                pass
            raise

    def verify_bundle(self):
        receipt_path = self.web / "build-receipt.json"
        receipt = json.loads(receipt_path.read_text())
        self.report["build_receipt_sha256"] = sha256(receipt_path)
        self.report["build_receipt"] = receipt
        for name, digest in receipt["outputs"].items():
            path = self.web / name
            require(path.is_file(), "Missing web output: " + name)
            require(sha256(path) == digest, "Web output differs from build receipt: " + name)
        self.start_hashes = {str(p.relative_to(self.web)): sha256(p) for p in self.web.iterdir() if p.is_file()}
        stale = []
        for name, digest in receipt["inputs"].items():
            source = ROOT / name
            if not source.is_file() or sha256(source) != digest:
                stale.append(name)
        self.report["source_mismatches"] = stale
        require(not stale or self.args.allow_stale_source,
                "Web build is stale against current source: " + ", ".join(stale))
        self.check("receipt-bound offline bundle", {"outputs": len(receipt["outputs"]), "current_source": not stale})

    def status(self):
        return self.page.evaluate("window.lab.status()")

    def advance(self, ticks):
        return self.page.evaluate("""n => {
            for (let i=0;i<n;++i) window.lab.api.advance(16667);
            window.lab.draw(1); return window.lab.status();
        }""", ticks)

    def select(self, mode, scene=0, seed=0x12345678):
        return self.page.evaluate("""p => {
            const a=window.lab.api;
            if (!a.mode(p.mode) || !a.scene(p.scene,p.seed)) throw Error('Mode/scene rejected');
            a.quality(1); a.calm(1); a.guidance(1);
            window.lab.sync(); window.lab.draw(1); return window.lab.status();
        }""", {"mode": mode, "scene": scene, "seed": seed})

    def point(self, x, y):
        self.page.locator("#screen").scroll_into_view_if_needed()
        box = self.page.locator("#screen").bounding_box()
        require(box and box["width"] > 0 and box["height"] > 0, "Canvas has no displayed bounds")
        return box["x"] + (x + .5) * box["width"] / 320, box["y"] + (y + .5) * box["height"] / 240

    def pointer_click(self, x, y):
        px, py = self.point(x, y)
        self.page.mouse.click(px, py)

    def capture(self, name, full=False):
        self.page.evaluate("window.lab.draw(1)")
        path = self.output / (name + ("-page.png" if full else ".png"))
        if full:
            self.page.screenshot(path=str(path), full_page=True)
        else:
            self.page.locator("#screen").screenshot(path=str(path))
        self.report["captures"][path.name] = {"sha256": sha256(path), "bytes": path.stat().st_size, "status": self.status()}
        if not full:
            raw = self.output / (name + "-320x240.png")
            data = self.page.evaluate("document.getElementById('screen').toDataURL('image/png')")
            raw.write_bytes(base64.b64decode(data.split(",", 1)[1]))
            self.report["captures"][raw.name] = {"sha256": sha256(raw), "bytes": raw.stat().st_size,
                                                 "scope": "actual native320x240 canvas bitmap", "status": self.status()}

    def real_controls(self):
        # Actual browser keyboard events drive the shared InputRouter.
        self.select(1)
        self.page.locator("#screen").focus()
        before = self.status()
        self.page.keyboard.down("d")
        after = self.advance(60)
        require(after["x"] > before["x"] + 1, "Real keyboard failed to move Sideworld")
        self.page.keyboard.up("d")
        self.check("actual keyboard movement", {"before": before["x"], "after": after["x"]})

        # A held key cannot leak across mode replacement. Its actual release
        # and a new press are required before the rover moves.
        self.page.keyboard.down("d")
        self.page.locator('.mode[data-mode="2"]').click()
        before = self.status()
        after = self.advance(30)
        require(after["x"] == before["x"] and after["z"] == before["z"], "Held key leaked across mode switch")
        self.page.keyboard.up("d")
        self.page.keyboard.down("d")
        after = self.advance(20)
        self.page.keyboard.up("d")
        require(abs(after["x"] - before["x"]) + abs(after["z"] - before["z"]) > .1,
                "Fresh key acquisition was blocked after release")
        self.check("held-key transition release fence")

        # World coordinates are mapped through actual responsive canvas bounds.
        for width in (1280, 680):
            self.page.set_viewport_size({"width": width, "height": 1000})
            self.select(2, seed=103)
            self.pointer_click(170, 127)  # visible top of world cell (6,5)
            after = self.advance(150)
            require(abs(after["x"] - 6.5) < .25 and abs(after["z"] - 5.5) < .25,
                    "Scaled world tap selected the wrong terrain at viewport " + str(width))
        self.check("scaled pointer-to-world picking", {"viewport_widths": [1280, 680]})

        # Independently specified16:9 replaced-element geometry models the
        # fullscreen contain case. A640x360canvas has an actual480x360bitmap,
        # centred with80pxsidebars. Do not copy the app's coordinate function.
        self.page.set_viewport_size({"width": 1280, "height": 1000})
        self.select(2, seed=103)
        old_style = self.page.locator("#screen").get_attribute("style")
        self.page.locator("#screen").evaluate("c=>{c.style.width='640px';c.style.height='360px';c.style.objectFit='contain';c.style.aspectRatio='auto';}")
        self.page.locator("#screen").scroll_into_view_if_needed()
        box = self.page.locator("#screen").bounding_box()
        require(abs(box["width"] - 640) < 1 and abs(box["height"] - 360) < 1, "Letterbox fixture has incorrect dimensions")
        self.page.mouse.click(box["x"] + 80 + 170.5 * 1.5, box["y"] + 127.5 * 1.5)
        after = self.advance(150)
        require(abs(after["x"] - 6.5) < .25 and abs(after["z"] - 5.5) < .25, "Contained bitmap offset was ignored during picking")
        self.select(2, seed=103)
        self.page.mouse.click(box["x"] + 80 + 200.5 * 1.5, box["y"] + 142.5 * 1.5)
        before = self.advance(15)
        self.page.mouse.click(box["x"] + 20, box["y"] + 180)  # actual left letterbox
        after = self.advance(90)
        require(after["x"] == before["x"] and after["z"] == before["z"], "Letterbox contact failed to cancel previous movement")
        self.page.locator("#screen").evaluate("(c,s)=>{if(s===null)c.removeAttribute('style');else c.setAttribute('style',s);}", old_style)
        self.check("contained640x360canvas picking and invalid letterbox cancellation", {"bitmap": [480, 360], "sidebars_px": 80})

        self.select(2, seed=103)
        start = self.point(100, 100)
        end = self.point(200, 100)
        self.page.mouse.move(*start)
        self.page.mouse.down()
        self.page.mouse.move(*end, steps=1)
        self.page.mouse.up()
        after = self.advance(120)
        require(after["x"] == 5.5 and after["z"] == 5.5, "World drag became an unintended target tap")
        self.check("drag versus tap isolation")

        # The touch footer jump works without a second simultaneous contact.
        self.select(1)
        before = self.status()
        self.pointer_click(120, 228)
        after = self.advance(12)
        require(after["y"] < before["y"] - .5, "Single-contact footer did not jump")
        self.check("single-contact sideworld jump footer")

        self.select(1)
        right = self.point(280, 228)
        raised = self.point(280, 195)
        self.page.mouse.move(*right)
        self.page.mouse.down()
        before = self.advance(15)
        self.page.mouse.move(*raised)
        after = self.advance(12)
        require(after["x"] > before["x"] and after["y"] < before["y"] - .5,
                "Single held footer contact failed to walk and swipe-jump")
        self.page.mouse.move(*right)
        before = self.advance(90)
        self.page.mouse.move(*raised)
        after = self.advance(12)
        require(after["x"] > before["x"] and after["y"] < before["y"] - .5,
                "Returning the held finger failed to rearm a second jump")
        self.page.mouse.up()
        self.check("single-contact footer walk, swipe-jump and hysteresis rearm")

        self.select(0)
        hover = self.point(200, 228)
        self.page.mouse.move(*hover)
        self.page.mouse.down()
        after = self.advance(90)
        self.page.mouse.up()
        require(after["speed"] < .05, "Held HOVER footer did not stop forward flight")
        after = self.advance(90)
        require(after["speed"] > 1, "Release of temporary HOVER did not restore enabled cruise")
        self.pointer_click(120, 228)
        after = self.advance(90)
        require(after["speed"] < .05, "CRUISE toggle footer did not enter persistent hover")
        self.pointer_click(120, 228)
        after = self.advance(90)
        require(after["speed"] > 1, "CRUISE footer did not resume flight")
        self.check("single-contact flight hover and cruise footers")

        self.select(2, seed=103)
        self.pointer_click(200, 142)  # a farther visible opening-pad route
        self.advance(20)
        stop = self.point(40, 228)
        self.page.mouse.move(*stop)
        self.page.mouse.down()
        self.advance(30)
        self.page.mouse.up()
        before = self.status()
        after = self.advance(90)
        require(after["x"] == before["x"] and after["z"] == before["z"], "STOP footer retained a destination")
        self.check("single-contact rover stop footer")
        self.page.set_viewport_size({"width": 1280, "height": 1000})

    def transitions_and_pause(self):
        self.select(2, seed=103)
        self.pointer_click(170, 127)
        self.advance(10)
        self.pointer_click(294, 8)
        require(self.status()["paused"], "In-canvas MENU did not pause")
        before = self.status()
        self.page.keyboard.down("d")
        after = self.advance(60)
        require(after["ticks"] == before["ticks"] and after["x"] == before["x"], "Menu advanced simulation")
        self.page.keyboard.press("Escape")
        after = self.advance(30)
        require(not after["paused"] and after["x"] == before["x"] and after["z"] == before["z"],
                "Resume retained a target or a key held through the menu")
        self.page.keyboard.up("d")
        self.check("in-canvas menu, pause isolation and resume cancellation")

        self.select(2, seed=103)
        self.pointer_click(170, 127)
        self.advance(10)
        # Dispatch the actual browser blur event path. This is explicit event
        # qualification, not a claim about any particular desktop/window manager.
        self.page.evaluate("window.dispatchEvent(new Event('blur'))")
        require(self.status()["paused"], "Browser blur listener failed to pause")
        before = self.status()
        self.page.locator("#pause").click()
        after = self.advance(90)
        require(not after["paused"] and after["x"] == before["x"] and after["z"] == before["z"],
                "Focus-loss cancellation retained a persistent target")
        self.check("browser blur-event cancellation", {"event_method": "DOM blur dispatch through registered browser listener"})

        self.select(1)
        self.page.locator("#scene").select_option("2")
        require(self.status()["scene"] == 2, "Visible scenario selector did not switch stage")
        self.page.locator("#seed").fill("4294967295")
        self.page.locator("#apply-seed").click()
        require(self.status()["seed"] == 0xFFFFFFFF, "Visible seed control truncated uint32 seed")
        self.page.locator("#screen").focus()
        self.page.keyboard.down("d")
        self.advance(30)
        self.page.keyboard.up("d")
        self.page.locator("#restart").click()
        require(self.status()["ticks"] == 0 and self.status()["collected"] == 0 and self.status()["scene"] == 2,
                "Visible restart failed its state/reset contract")
        self.check("scenario, uint32 seed and restart UI")

        # Settings are changed through real controls and must return with mode.
        self.select(0)
        self.page.locator("#quality").select_option("0")
        self.page.locator("#calm").uncheck()
        self.page.locator("#guidance").uncheck()
        self.page.locator('.mode[data-mode="1"]').click()
        require(self.page.locator("#guidance").is_checked(), "Guidance UI inherited another mode's setting")
        self.page.locator("#quality").select_option("2")
        self.page.locator('.mode[data-mode="0"]').click()
        state = self.status()
        require(state["quality"] == 0 and not state["calm"] and not state["guidance"], "C++ per-mode settings were not retained")
        require(self.page.locator("#quality").input_value() == "0" and not self.page.locator("#calm").is_checked()
                and not self.page.locator("#guidance").is_checked(), "Visible settings disagree with C++ state")
        self.check("per-mode quality, calm and guidance persistence")

    def renderer_and_lifecycle(self):
        hashes = []
        for mode, count in ((0, 3), (1, 3), (2, 1)):
            for scene in range(count):
                self.select(mode, scene, 103 if mode == 2 else 0x12345678)
                values = self.page.evaluate("""() => {
                    const a=window.lab.api; a.quality(0); window.lab.draw(1); const reference=window.lab.status().hash;
                    a.quality(1); window.lab.draw(1); const cached=window.lab.status().hash;
                    return {reference,cached};
                }""")
                require(values["reference"] == values["cached"], f"WASM scalar/cache pixel mismatch mode{mode} scene{scene}")
                hashes.append(values["cached"])
                self.capture(f"mode{mode}-scene{scene}-opening")
                if scene == 0:
                    self.capture(f"mode{mode}-scene{scene}-opening", full=True)
        require(len(set(hashes)) == 7, "Authored scene render hashes are not distinct")
        self.check("all seven actual WASM scenes and exact reference/cache pixels", {"hashes": hashes})

        result = self.page.evaluate("""() => {
            let switched=0;
            for(let i=0;i<45;++i) {
                const mode=i%3, scene=mode===2?0:(Math.floor(i/3)%3);
                if(!window.lab.api.mode(mode)||!window.lab.api.scene(scene,i))throw Error('transition rejected');
                window.lab.step({x:.1});window.lab.draw(1);++switched;
            }
            return {switched,status:window.lab.status()};
        }""")
        require(result["switched"] == 45, "Repeated mode/scene replacement failed")
        self.check("45 repeated mode/scene replacements", result)

        # Genuine RAF-driven simulation runs once; the rest uses a deterministic
        # clock to isolate controls and allow exact input replay.
        self.select(0)
        self.page.evaluate("window.lab.setManual(false)")
        self.page.wait_for_timeout(700)
        self.page.evaluate("window.lab.setManual(true)")
        result = self.status()
        require(result["ticks"] >= 15 and result["speed"] > 0, "Real browser animation loop did not advance flight")
        self.check("real requestAnimationFrame-driven C++ simulation", {"ticks_in_700ms_window": result["ticks"]})

    @staticmethod
    def csv_inputs(path, flight=False):
        with path.open(newline="") as handle:
            records = list(csv.DictReader(handle))
        if flight:
            return [{"x": int(r["x_q256"]) / 256, "y": int(r["y_q256"]) / 256,
                     "throttle": int(r["throttle_q256"]) / 256, "held": int(r["held"]), "pressed": int(r["pressed"])} for r in records]
        return [{"x": float(r["x"]), "y": float(r["y"]), "held": int(r["held"]), "pressed": int(r["pressed"])} for r in records]

    def replay(self, mode, scene, path, inputs, seed, expected_total, suffix=""):
        require(inputs, "Empty input trace: " + str(path))
        self.select(mode, scene, seed)
        start = time.perf_counter()
        middle = len(inputs) // 2
        for part, rows in (("middle", inputs[:middle]), ("complete", inputs[middle:])):
            state = self.page.evaluate("""rows => {
                for(let i=0;i<rows.length;++i){window.lab.step(rows[i]);if(i%30===0)window.lab.draw(1);}
                window.lab.sync();window.lab.draw(1);return window.lab.status();
            }""", rows)
            self.capture(f"mode{mode}-scene{scene}{suffix}-{part}")
        require(state["ticks"] == len(inputs), "Trace tick count changed in browser replay")
        require(state["complete"] and state["collected"] == expected_total,
                f"Ordinary-input challenge did not complete in WASM mode{mode} scene{scene}: {state}")
        self.report["playthroughs"].append({
            "mode": mode, "scene": scene, "seed": seed, "trace": str(path.resolve()),
            "trace_sha256": sha256(path), "input_ticks": len(inputs), "elapsed_execution_ms": (time.perf_counter() - start) * 1000,
            "input_scope": "ordinary post-routing Input; no pose, world, progress or completion mutation", "result": state,
        })
        self.check(f"ordinary-input full playthrough mode{mode} scene{scene}{suffix}", {"ticks": len(inputs), "collected": state["collected"]})

    def playthroughs(self):
        for scene in range(3):
            path = self.args.flight_traces / f"aviator-{scene}-input.csv"
            self.replay(0, scene, path, self.csv_inputs(path, flight=True), 0x12345678, 5)
        for scene in range(3):
            path = self.args.sideworld_traces / f"scene-{scene}-input.csv"
            self.replay(1, scene, path, self.csv_inputs(path), 0x12345678, 3)
        tunnel = self.args.sideworld_traces / "foundry-service-tunnel-input.csv"
        if tunnel.is_file():
            self.replay(1, 2, tunnel, self.csv_inputs(tunnel), 0x12345678, 3, "-service-tunnel")
        path = self.args.isometric_trace
        records = [json.loads(line) for line in path.read_text().splitlines()]
        inputs = [{"x": r["input_x"], "y": r["input_y"], "held": r["held"], "pressed": r["pressed"]} for r in records]
        self.replay(2, 0, path, inputs, 103, 4)
        final = self.status()
        require(abs(final["x"] - records[-1]["x"]) < 0.0001 and abs(final["z"] - records[-1]["z"]) < 0.0001,
                "Isometric native/browser input replay position diverged")
        self.check("native/browser rover end-position agreement", {"tolerance_cells": .0001})

    def run(self):
        try:
            self.verify_bundle()
            with sync_playwright() as playwright:
                browser_type = getattr(playwright, self.args.browser)
                options = {"headless": True}
                if self.args.executable:
                    options["executable_path"] = str(self.args.executable.resolve())
                if self.args.browser == "chromium":
                    options["args"] = ["--disable-dev-shm-usage", "--no-sandbox"]
                browser = browser_type.launch(**options)
                self.report["browser_version"] = browser.version
                context = browser.new_context(viewport={"width": 1280, "height": 1000}, offline=True, device_scale_factor=1)
                context.on("request", lambda request: self.report["http_requests"].append(request.url)
                           if request.url.startswith(("http:", "https:")) else None)
                self.page = context.new_page()
                self.page.on("pageerror", lambda error: self.report["page_errors"].append(str(error)))
                self.page.on("console", lambda message: self.report["console_errors"].append(message.text)
                             if message.type == "error" else None)
                self.page.goto((self.web / "index.html").as_uri() + "?test=1", wait_until="load")
                self.page.wait_for_function("window.lab && window.lab.ready", timeout=30000)
                require(not self.page.locator("#error").is_visible(), "Evaluator reported a startup error")
                self.report["user_agent"] = self.page.evaluate("navigator.userAgent")
                self.check("file:// startup with actual embedded WebAssembly", self.status())
                self.stage(self.real_controls)
                self.stage(self.transitions_and_pause)
                self.stage(self.renderer_and_lifecycle)
                if not self.args.skip_playthroughs:
                    self.stage(self.playthroughs)
                require(not self.report["http_requests"], "Offline evaluator attempted HTTP(S): " + str(self.report["http_requests"]))
                require(not self.report["page_errors"], "Browser JavaScript errors: " + str(self.report["page_errors"]))
                require(not self.report["console_errors"], "Browser console errors: " + str(self.report["console_errors"]))
                self.check("no runtime network requests or browser errors")
                context.close()
                browser.close()
            end_hashes = {str(p.relative_to(self.web)): sha256(p) for p in self.web.iterdir() if p.is_file()}
            require(end_hashes == self.start_hashes, "Web package changed during browser qualification")
            self.report["tested_web_files"] = self.start_hashes
            self.report["source_mismatches_at_end"] = [name for name, digest in self.report["build_receipt"]["inputs"].items()
                if not (ROOT / name).is_file() or sha256(ROOT / name) != digest]
            require(not self.report["source_mismatches_at_end"] or self.args.allow_stale_source,
                    "Source changed during browser qualification: " + ", ".join(self.report["source_mismatches_at_end"]))
            self.report["all_passed"] = True
            self.report["qualification_scope"] = "full" if not self.args.skip_playthroughs and not self.report["source_mismatches"] and not self.report["source_mismatches_at_end"] else "preliminary"
            return 0
        except Exception as error:
            self.report["error"] = str(error)
            self.report["traceback"] = traceback.format_exc()
            print("BROWSER QUALIFICATION FAILED: " + str(error), file=sys.stderr)
            if self.page:
                try:
                    self.page.screenshot(path=str(self.output / "failure-page.png"), full_page=True)
                except Exception:
                    pass
            return 1
        finally:
            self.report["utc_end"] = time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime())
            report_path = self.output / "browser-qualification.json"
            report_path.write_text(json.dumps(self.report, indent=2) + "\n")
            print("Evidence: " + str(report_path), flush=True)


if __name__ == "__main__":
    raise SystemExit(BrowserQualification(arguments()).run())
