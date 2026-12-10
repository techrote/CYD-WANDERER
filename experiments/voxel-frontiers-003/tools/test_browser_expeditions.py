#!/usr/bin/env python3
"""Qualify new expeditions through the actual offline WASM InputRouter.

Legacy eight-route checks remain in test_browser.py. New CSV routes drive
registered DOM keyboard listeners or the C++ pointer boundary, never lab_step.
Accelerated fixed-tick replay is explicitly distinct from elapsed human play.
"""
from __future__ import annotations
import base64
import csv
import json
import time
from pathlib import Path
from test_browser import BrowserQualification, arguments, require, sha256, ROOT

NATIVE = ROOT / "build/native"

class ExpeditionQualification(BrowserQualification):
    def __init__(self, args):
        super().__init__(args)
        self.report["successor_test_script_sha256"] = sha256(Path(__file__))
        self.report["new_routes"] = []

    def renderer_and_lifecycle(self):
        super().renderer_and_lifecycle()
        expected = [8, 9, 4]
        counts = self.page.evaluate("[0,1,2].map(m=>window.lab.api.modeScenes(m))")
        require(counts == expected, "Unexpected public campaign scene inventory")
        values = []
        for mode, count in enumerate(expected):
            for scene in range(1 if mode == 2 else 3, count):
                self.select(mode, scene, 0x12345678)
                pair = self.page.evaluate("""() => {
                    const a=window.lab.api;a.quality(0);window.lab.draw(1);const reference=window.lab.status().hash;
                    a.quality(1);window.lab.draw(1);return {reference,balanced:window.lab.status().hash};
                }""")
                require(pair["reference"] == pair["balanced"], "New scene Reference/Balanced pixels differ")
                values.append({"mode": mode, "scene": scene, **pair})
                self.capture(f"mode{mode}-scene{scene}-opening")
        require(len({v["balanced"] for v in values}) == 14, "New scenes should have distinct rendered geometry")
        self.check("all fourteen successor authored scenes, exact Reference/Balanced pixels", values)

    @staticmethod
    def rows(path):
        require(path.is_file(), "Missing source-bound native control trace: " + str(path))
        with path.open(newline="") as stream:
            return list(csv.DictReader(stream))

    @staticmethod
    def key_rows(rows):
        return [{"x": float(r.get("input_x", r.get("x", 0))),
                 "y": float(r.get("input_y", r.get("y", 0))),
                 "throttle": float(r.get("throttle", 0)),
                 "held": int(r["held"]), "pressed": int(r["pressed"])} for r in rows]

    def key_replay(self, mode, scene, path, suffix=""):
        source = self.rows(path)
        rows = self.key_rows(source)
        self.page.evaluate("""()=>{for(let k=0;k<10;++k)window.lab.api.key(k,0);window.lab.api.pointer(0,0,0,0);}""")
        self.select(mode, scene, 103 if mode == 2 else 0x12345678)
        self.page.evaluate("""()=>{window.lab.api.calm(0);window.lab._routeKeys=Array(10).fill(false);}""")
        started = time.perf_counter()
        middle = len(rows)//2
        for part, inputs in (("middle",rows[:middle]),("complete",rows[middle:])):
            state = self.dom_keys(inputs)
            self.capture(f"mode{mode}-scene{scene}{suffix}-keyboard-{part}")
        require(state["ticks"] == len(rows), "New keyboard replay fixed tick count differs")
        require(state["complete"] and state["collected"] == state["total"], "New keyboard route incomplete: " + str(state))
        last=source[-1]
        if mode == 1:
            require(abs(state["x"]-float(last["player_x"]))<.0001 and abs(state["y"]-float(last["player_y"]))<.0001,
                    "Sideworld native/DOM-keyboard final position differs")
        if mode == 2:
            require(abs(state["x"]-float(last["x"]))<.0001 and abs(state["z"]-float(last["z"]))<.0001,
                    "Mesa native/DOM-keyboard final position differs")
        item={"mode":mode,"scene":scene,"variant":suffix or "mandatory","trace":str(path),
              "trace_sha256":sha256(path),"input_ticks":len(rows),"result":state,
              "elapsed_execution_ms":(time.perf_counter()-started)*1000,
              "controller":"DOM KeyboardEvent through actual registered listener and C++ InputRouter",
              "clock":"accelerated fixed 60 Hz; not human play duration"}
        self.report["new_routes"].append(item)
        self.check(f"new ordinary DOM-keyboard route mode{mode} scene{scene}{suffix}",item)
        return state

    def dom_keys(self, rows):
        return self.page.evaluate("""rows=>{
            const codes=['KeyA','KeyD','KeyW','KeyS','Space','KeyE','ShiftLeft','KeyC','Equal','Minus'];
            let previous=window.lab._routeKeys||Array(10).fill(false);
            for(let n=0;n<rows.length;++n){const r=rows[n],bits=r.held|r.pressed;
                const next=[r.x<0,r.x>0,r.y>0,r.y<0,!!(bits&1),!!(bits&2),!!(r.held&4),!!(bits&8),r.throttle>0,r.throttle<0];
                for(let k=0;k<10;++k)if(next[k]!==previous[k])window.dispatchEvent(new KeyboardEvent(next[k]?'keydown':'keyup',{code:codes[k],bubbles:true,cancelable:true}));
                previous=next;window.lab.api.advance(16667);if(n%60===0)window.lab.draw(1);
            }window.lab._routeKeys=previous;window.lab.sync();window.lab.draw(1);return window.lab.status();
        }""",rows)

    def pointer_replay(self, scene, path):
        rows=self.rows(path)
        self.page.evaluate("()=>{for(let k=0;k<10;++k)window.lab.api.key(k,0);window.lab.api.pointer(0,0,0,0);}")
        self.select(0,scene)
        self.page.evaluate("window.lab.api.pointer(0,160,100,1)")
        events=[{k:int(row[k]) for k in ("down","x","y","advance_us")} for row in rows]
        state=self.page.evaluate("""events=>{
            let ticks=0;
            for(const e of events){if(e.down<0){window.lab.api.advance(e.advance_us);if(++ticks%60===0)window.lab.draw(1);}
              else window.lab.api.pointer(e.down,e.x,e.y,1);}
            window.lab.sync();window.lab.draw(1);return window.lab.status();
        }""",events)
        expected=sum(1 for e in events if e["down"]<0)
        require(state["ticks"]==expected and state["complete"] and state["collisions"]==0,
                "Single-contact flight pointer route did not complete cleanly: "+str(state)+" expected_ticks="+str(expected))
        require(state["clearance"]<=3.25 and state["speed"]<.5,"Flight completion is not a settled landing")
        self.capture(f"mode0-scene{scene}-pointer-landed")
        item={"mode":0,"scene":scene,"trace_sha256":sha256(path),"events":len(events),"input_ticks":expected,
              "controller":"actual C++ InputRouter pointer boundary; one contact; no pose setters","result":state}
        self.report["new_routes"].append(item)
        self.check(f"new single-contact pointer flight and real landing scene{scene}",item)

    def other_pointer_replay(self, mode, scene, path, suffix=""):
        source=self.rows(path)
        self.page.evaluate("()=>{for(let k=0;k<10;++k)window.lab.api.key(k,0);window.lab.api.pointer(0,0,0,0);}")
        self.select(mode,scene,103 if mode==2 else 0x12345678)
        self.page.evaluate("()=>{window.lab.api.calm(0);window.lab.api.pointer(0,160,100,1);}")
        events=[]
        for row in source:
            kind=row.get("event",row.get("kind"))
            events.append({"kind":kind,"down":int(row.get("down") or 0),"x":int(row.get("x") or 0),
                           "y":int(row.get("y") or 0),"valid":int(row.get("valid") or 1)})
        state=self.page.evaluate("""events=>{
          let count=0;
          for(const e of events){
            if(e.kind==='prepare')window.lab.draw(1);
            else if(e.kind==='pointer')window.lab.api.pointer(e.down,e.x,e.y,e.valid);
            else {window.lab.api.advance(16667);if(++count%60===0)window.lab.draw(1);}
          }window.lab.sync();window.lab.draw(1);return window.lab.status();
        }""",events)
        require(state["complete"] and state["collected"]==state["total"],"Pointer campaign route incomplete: "+str(state))
        self.capture(f"mode{mode}-scene{scene}{suffix}-pointer-complete")
        item={"mode":mode,"scene":scene,"variant":suffix or "mandatory","trace_sha256":sha256(path),
              "events":len(events),"controller":"actual C++ single-contact pointer InputRouter","result":state}
        self.report["new_routes"].append(item)
        self.check(f"new single-contact pointer route mode{mode} scene{scene}{suffix}",item)

    def scaled_landing(self):
        path=NATIVE/"aviator-test_expedition-captures/sector-3-keys.csv"
        rows=self.key_rows(self.rows(path))
        require(rows[-1]["pressed"]&2,"Expected final landing confirmation control")
        for width in (1280,680):
            self.page.set_viewport_size({"width":width,"height":1000})
            self.page.evaluate("()=>{for(let k=0;k<10;++k)window.lab.api.key(k,0);}")
            self.select(0,3)
            self.page.evaluate("window.lab._routeKeys=Array(10).fill(false)")
            before=self.dom_keys(rows[:-1])
            require(not before["complete"] and before["speed"]<.5 and before["clearance"]<=3.25,
                    "Ordinary approach did not reach the landing confirmation fixture")
            self.pointer_click(288,190)
            after=self.advance(1)
            require(after["complete"],"Actual scaled LAND tap failed")
        self.page.set_viewport_size({"width":1280,"height":1000})
        self.check("actual scaled browser LAND control after full ordinary approach",{"widths":[1280,680]})

    def progress_and_replay(self):
        for mode,total in ((0,5),(1,5),(2,3)):
            self.page.evaluate("m=>window.lab.api.mode(m)",mode)
            s=self.status()
            require(s["campaign_done"]==total,"Campaign completion bits missing")
            self.page.locator("#campaign").click()
            s=self.status()
            require(s["scene"]==(1 if mode==2 else 8 if mode==1 else 3) and s["campaign_done"]==total and s["ticks"]==0,
                    "Completed expedition replay did not retain journal/reset entrance")
        self.check("all original 002 campaigns complete, retained and advancing to 003 content")

        payload=self.page.evaluate("window.lab.api.save()")
        before=self.status()
        wrong=payload[:12]+("0" if payload[12]!="0" else "1")+payload[13:]
        require(not self.page.evaluate("p=>window.lab.api.load(p)",wrong),"Corrupt progress accepted")
        require(self.page.evaluate("window.lab.api.save()")==payload,"Corrupt progress altered retained state")
        invalid={"format":"CYD-VOXEL-EXPEDITIONS-002-PROGRESS","version":1,"payload":wrong}
        self.page.locator("#save-file").set_input_files({"name":"invalid.json","mimeType":"application/json","buffer":json.dumps(invalid).encode()})
        self.page.wait_for_function("document.getElementById('save-state').textContent.includes('validation failed')")
        require(self.page.evaluate("window.lab.api.save()")==payload,"Invalid UI import changed progress")
        with self.page.expect_download() as download:
            self.page.locator("#export-save").click()
        exported=json.loads(Path(download.value.path()).read_text())
        require(exported["payload"]==payload,"Exported progress is not exact C++ payload")
        self.page.evaluate("()=>{window.lab.api.mode(1);window.lab.api.scene(4,81);}")
        self.page.locator("#save-file").set_input_files({"name":"valid.json","mimeType":"application/json","buffer":json.dumps(exported).encode()})
        self.page.wait_for_function("s=>window.lab.status().mode===s.mode && window.lab.status().scene===s.scene",arg=before)
        restored=self.page.evaluate("window.lab.api.save()")
        require(restored[:80]==payload[:80] and restored[88:120]==payload[88:120],"Imported stable progress fields differ")
        require(self.status()["ticks"]==0 and self.status()["mode"]==before["mode"],"Import did not resume at entrance")
        self.check("progress export, atomic CRC rejection and validated import through real UI")

        self.select(1,3)
        self.page.locator("#record").click()
        self.page.locator("#screen").focus()
        self.page.keyboard.down("d")
        self.advance(45)
        self.page.keyboard.press("Space")
        self.advance(25)
        self.page.keyboard.up("d")
        self.advance(30)
        recorded=self.status()
        with self.page.expect_download() as download:
            self.page.locator("#record").click()
        trace=json.loads(Path(download.value.path()).read_text())
        require(trace["ticks"]==recorded["ticks"] and len(trace["events"])>=4,"UI recording omitted ordinary controls")
        self.page.locator("#replay-file").set_input_files({"name":"route.json","mimeType":"application/json","buffer":json.dumps(trace).encode()})
        self.page.wait_for_function("!document.getElementById('replay-stop').hidden")
        final=self.page.evaluate("n=>window.lab.replayTicks(n+1)",trace["ticks"])
        require(all(final[k]==recorded[k] for k in ("x","y","z","ticks","collected","complete")),"UI replay state differs")
        rejected=self.page.evaluate("""()=>{const before=window.lab.api.save();try{window.lab.startReplay({format:'bad'});}catch(e){return window.lab.api.save()===before;}return false;}""")
        require(rejected,"Malformed replay changed game")
        self.check("actual UI keyboard recording, bounded replay validation and exact end-state replay",
                   {"events":len(trace["events"]),"ticks":trace["ticks"]})


        # Real scaled pointer events are recorded with the last displayed
        # interpolation phase, then replayed at a different presentation cadence.
        self.select(2,1,103)
        self.page.evaluate("window.lab.api.calm(0)")
        self.page.locator("#record").click()
        samples=self.rows(NATIVE/"isometric-test_expedition-captures/mesa-1-pointer.csv")
        ticks=0
        for row in samples:
            event=row["event"]
            if event=="prepare":
                self.page.evaluate("window.lab.draw(0.37)")
            elif event=="pointer":
                px,py=self.point(int(row["x"]),int(row["y"]))
                self.page.mouse.move(px,py)
                self.page.mouse.down() if int(row["down"]) else self.page.mouse.up()
            else:
                self.advance(1);ticks+=1
                if ticks>=180:break
        self.page.mouse.up()
        recorded=self.status()
        with self.page.expect_download() as download:self.page.locator("#record").click()
        trace=json.loads(Path(download.value.path()).read_text())
        require(any(e["type"]=="frame" for e in trace["events"]),"Pointer recording omitted displayed view")
        self.page.evaluate("v=>window.lab.startReplay(v)",trace)
        final=self.page.evaluate("n=>window.lab.replayTicks(n+1)",trace["ticks"])
        require(all(final[k]==recorded[k] for k in ("x","y","z","ticks","collected","complete")),
                "Actual pointer record/replay differs with recorded view: "+str(final))
        self.check("actual Mesa pointer recording retains displayed-view picking across replay cadence",
                   {"ticks":ticks,"events":len(trace["events"]),"final":final})

        # An idle recording must stop at the same bound as an event-heavy one.
        # Use the live elapsed-time path, including fractional fixed-step phase.
        self.select(1,3)
        self.page.locator("#record").click()
        with self.page.expect_download() as bounded_download:
            end=self.page.evaluate("""()=>{
              for(let i=0;i<27001&&window.lab.status().ticks<216000;++i)window.lab.advanceLive(133334);
              return window.lab.status();
            }""")
        bounded=json.loads(Path(bounded_download.value.path()).read_text())
        require(end["ticks"]==216000 and bounded["ticks"]==216000,
                "Idle recording escaped its fixed-tick limit")
        require(self.page.evaluate("v=>window.lab.validateReplay(v).ticks",bounded)==216000,
                "The recorder exported an invalid boundary trace")
        self.page.evaluate("v=>window.lab.startReplay(v)",bounded)
        end_replay=self.page.evaluate("window.lab.replayTicks(216001)")
        require(all(end_replay[k]==end[k] for k in ("x","y","z","ticks","collected","complete")),
                "Long bounded replay changed fixed-step state")
        self.check("idle recording auto-stops at216000 ticks and long replay retains exact fixed-step state",
                   {"ticks":bounded["ticks"],"events":len(bounded["events"])})

        self.select(0,3)
        comparison=self.page.evaluate("()=>window.lab.benchmark({downloadResult:false})")
        require(comparison["reference_balanced_exact"],"Interactive renderer comparison found unequal pixels")
        require([q["draw_ms"]["n"] for q in comparison["qualities"]]==[64,64,32],"ABBA/BAAB sample counts changed")
        (self.output/"interactive-benchmark.json").write_text(json.dumps(comparison,indent=2)+"\n")
        self.check("interactive matched renderer laboratory and raw phase export",
                   {"raw_rows":len(comparison["raw"]),"reference_balanced_exact":True,"scope":comparison["scope"]})


    def packaged_replays(self):
        index_path=self.web/"media/replays/INDEX.json"
        if not index_path.is_file():return
        index=json.loads(index_path.read_text())
        require(len(index)>=40,"Packaged replay library incomplete")
        results=[]
        for number,item in enumerate(index):
            path=self.web/"media"/item["file"]
            trace=json.loads(path.read_text())
            if number==0:
                self.page.locator("#replay-file").set_input_files({"name":path.name,"mimeType":"application/json","buffer":path.read_bytes()})
                self.page.wait_for_function("!document.getElementById('replay-stop').hidden")
            else:self.page.evaluate("v=>window.lab.startReplay(v)",trace)
            final=self.page.evaluate("n=>window.lab.replayTicks(n+1)",trace["ticks"])
            require(final["ticks"]==trace["ticks"] and final["complete"] and final["collected"]==final["total"],
                    "Packaged ordinary-input replay incomplete: "+str(item)+" "+str(final))
            if trace.get("final"):
                require(all(final[k]==trace["final"][k] for k in ("x","y","z","ticks","collected","complete")),
                        "Packaged replay final state differs: "+path.name+" expected="+str(trace["final"])+" actual="+str({k:final[k] for k in trace["final"]}))
            results.append({"file":item["file"],"sha256":sha256(path),"final":final})
        (self.output/"packaged-replays.json").write_text(json.dumps(results,indent=2)+"\n")
        self.check("all forty packaged route files play through actual controller and bounded replay UI",
                   {"routes":len(results),"scope":"accelerated fixed ticks through ordinary input, no state setters"})

    def playthroughs(self):
        super().playthroughs()
        for scene in range(3,8):
            self.key_replay(0,scene,NATIVE/f"aviator-test_expedition-captures/sector-{scene}-keys.csv")
        for scene in range(3,8):
            folder=NATIVE/"sideworld-qualify_expeditions-captures"
            self.key_replay(1,scene,folder/f"scene-{scene}-keys.csv")
            self.key_replay(1,scene,folder/f"scene-{scene}-exploration-keys.csv","-exploration")
        self.key_replay(1,6,NATIVE/"sideworld-qualify_expeditions-captures/scene-6-high-road-keys.csv","-high-road")
        for scene in range(4):
            self.key_replay(2,scene,NATIVE/f"isometric-test_expedition-captures/mesa-{scene}-keyboard.csv")
        for scene in range(3,8):
            self.pointer_replay(scene,NATIVE/f"aviator-test_touch_expedition-captures/sector-{scene}-pointer.csv")
        for scene in range(3,8):
            folder=NATIVE/"sideworld-qualify_expeditions-captures"
            self.other_pointer_replay(1,scene,folder/f"scene-{scene}-pointer.csv")
            self.other_pointer_replay(1,scene,folder/f"scene-{scene}-exploration-pointer.csv","-exploration")
        self.other_pointer_replay(1,6,NATIVE/"sideworld-qualify_expeditions-captures/scene-6-high-road-pointer.csv","-high-road")
        for scene in range(1,4):
            self.other_pointer_replay(2,scene,NATIVE/f"isometric-test_expedition-captures/mesa-{scene}-pointer.csv")
        self.scaled_landing()
        self.progress_and_replay()
        self.packaged_replays()

if __name__=="__main__":
    args=arguments()
    if (args.web_dir/"media/evidence").is_dir():NATIVE=args.web_dir/"media/evidence"
    legacy=ROOT.parent/"voxel-tangents-001"
    # The qualified predecessor traces remain immutable and separately named.
    if args.flight_traces==ROOT/"aviator/evidence":args.flight_traces=legacy/"aviator/evidence"
    if args.sideworld_traces==ROOT/"sideworld/evidence":args.sideworld_traces=legacy/"sideworld/evidence"
    if args.isometric_trace==ROOT/"isometric/evidence/route-input-trace.jsonl":args.isometric_trace=legacy/"isometric/evidence/route-input-trace.jsonl"
    raise SystemExit(ExpeditionQualification(args).run())
