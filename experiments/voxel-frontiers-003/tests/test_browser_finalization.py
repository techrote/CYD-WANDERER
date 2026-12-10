#!/usr/bin/env python3
"""Verify browser-run source-drift failure without launching a browser.

The actual qualification runner and receipt/hash checks execute. Only browser
transport and interactive stages are replaced with inert test doubles; a source
file changes at browser close to reproduce a post-start qualification race.
This is a test of result finalization, not a browser qualification claim.
"""
from contextlib import ExitStack, redirect_stderr, redirect_stdout
import hashlib
import importlib.util
import io
import json
from pathlib import Path
import sys
import tempfile
from types import ModuleType, SimpleNamespace
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[1]


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def main():
    playwright = ModuleType("playwright")
    transport = ModuleType("playwright.sync_api")
    transport.sync_playwright = lambda: None
    with patch.dict(sys.modules, {"playwright": playwright, "playwright.sync_api": transport}):
        spec = importlib.util.spec_from_file_location("reviewed_browser_runner", ROOT / "tools/test_browser.py")
        runner = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(runner)

    parent = ROOT / "build/browser-finalization-test"
    parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix="fixture-", dir=parent) as temporary:
        fixture = Path(temporary)
        web = fixture / "web"
        web.mkdir()
        source = fixture / "source.cpp"
        source.write_text("qualified source\n")
        (web / "index.html").write_text("browser transport fixture\n")
        receipt = {"inputs": {"source.cpp": digest(source)}, "outputs": {"index.html": digest(web / "index.html")}}
        (web / "build-receipt.json").write_text(json.dumps(receipt))
        outcomes = []
        for drift in (False, True):
            source.write_text("qualified source\n")
            output = fixture / ("drift" if drift else "stable")
            page = SimpleNamespace(
                on=lambda *args: None,
                goto=lambda *args, **kwargs: None,
                wait_for_function=lambda *args, **kwargs: None,
                locator=lambda *args: SimpleNamespace(is_visible=lambda: False),
                evaluate=lambda expression: {} if expression == "window.lab.status()" else "inert-test-agent",
                screenshot=lambda **kwargs: None,
            )
            context = SimpleNamespace(on=lambda *args: None, new_page=lambda: page, close=lambda: None)

            def close_browser():
                if drift:
                    source.write_text("changed after startup\n")

            browser = SimpleNamespace(version="inert-test-browser", new_context=lambda **kwargs: context, close=close_browser)
            api = SimpleNamespace(chromium=SimpleNamespace(launch=lambda **kwargs: browser))

            class TransportContext:
                def __enter__(self):
                    return api

                def __exit__(self, *args):
                    return False

            args = SimpleNamespace(web_dir=web, output=output, browser="chromium", executable=None,
                                   allow_stale_source=False, skip_playthroughs=False)
            with ExitStack() as patches:
                patches.enter_context(patch.object(runner, "ROOT", fixture))
                patches.enter_context(patch.object(runner, "sync_playwright", TransportContext))
                patches.enter_context(patch.object(runner.importlib.metadata, "version", return_value="inert-test-transport"))
                qualification = runner.BrowserQualification(args)
                for name in ("real_controls", "transitions_and_pause", "renderer_and_lifecycle", "playthroughs"):
                    setattr(qualification, name, lambda: None)
                with redirect_stdout(io.StringIO()), redirect_stderr(io.StringIO()):
                    result = qualification.run()
            report = json.loads((output / "browser-qualification.json").read_text())
            assert report["source_mismatches"] == []
            if drift:
                assert result == 1 and report["all_passed"] is False
                assert report["source_mismatches_at_end"] == ["source.cpp"]
                assert "Source changed during browser qualification" in report["error"]
            else:
                assert result == 0 and report["all_passed"] is True
                assert report["qualification_scope"] == "full" and report["source_mismatches_at_end"] == []
            outcomes.append({"source_drift": drift, "exit_code": result, "reported_pass": report["all_passed"]})
        evidence = {"format": 1, "status": "PASS", "cases": outcomes,
                    "runner_sha256": digest(ROOT / "tools/test_browser.py"),
                    "test_sha256": digest(Path(__file__)),
                    "scope": "Actual runner finalization with inert browser transport; no real browser or game qualification"}
        (parent / "result.json").write_text(json.dumps(evidence, indent=2) + "\n")
        print(json.dumps(evidence))


if __name__ == "__main__":
    main()
