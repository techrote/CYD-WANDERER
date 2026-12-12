#!/usr/bin/env python3
"""Offline fixtures only. Actual original package is verified independently."""
import copy
import hashlib
import json
import os
import struct
import tempfile
import unittest
from pathlib import Path
import campaign as c

def table():
    rows=[(1,2,0x9000,0x5000,"nvs"),(1,0,0xe000,0x2000,"otadata"),(0,0x10,0x10000,0x140000,"app0"),(0,0x11,0x150000,0x140000,"app1"),(1,0x82,0x290000,0x160000,"spiffs"),(1,3,0x3f0000,0x10000,"coredump")]
    raw=b"".join(struct.pack("<HBBII16sI",0x50aa,t,s,o,n,label.encode().ljust(16,b"\0"),0) for t,s,o,n,label in rows)
    return (raw+b"\xeb\xeb"+b"\xff"*14+hashlib.md5(raw).digest()).ljust(0xc00,b"\xff")
def snapshot(frame=1,arm="empty",scene="crystal-run",case="A64",factor=1.0):
    range_,pose=c.CASES[scene][case]
    s={k:0 for k in c.METRICS};s.update(zip(c.POSE_KEYS,pose))
    s.update(frames=frame,ticks=frame*2,complete=False,projection_us=int(340000*factor),
      present_us=int(351000*factor),completed_interval_us=int(354000*factor),
      frame_ray_steps=1275608,max_ray_steps=144,shape_checks=12345,
      flat_shading_last_present=False,vertex_light_last_present=True,hudless_last_present=True,
      projection_parallel_requested=True,projection_parallel_last_present=True,row_parallel=True,
      worker_ready=True,projection_jobs_last_present=60,projection_service_legacy=False,worker_stack_highwater=2800)
    g=dict(corner_cache=True,job_rows=4,surface_requested=32,surface_last_present=32,scan_span_pixels=0,
      geometry_requested=3 if scene=="crystal-run" else 0,geometry_presented=3 if scene=="crystal-run" else 0,
      draw_cells_requested=range_,draw_cells_presented=range_,lcd_hz=40000000,
      nightwood=scene!="atlas",shape_lab=scene=="crystal-run",job_wall_us_max=6000,shape_checks=12345)
    r=dict(requested="native",presented="native",samples=76800,adaptive=False,edge_rays=0,projection_us=s["projection_us"],
           conversion_us=4000,submit_us=4000,dma_wait_us=1000,spi_ownership_us=330000,native_aborts=0)
    p=dict(projection_banded_last_present=True,present_includes_projection=True,projection_strips=30)
    m=dict(cpu_hz=240000000,display_hz=40000000,internal_free=50000,internal_min_free=48000,internal_largest=30000,
           dma_free=30000,dma_min_free=29000,dma_largest=20000,loop_stack_highwater_bytes=4000,worker_stack_highwater_bytes=2800)
    w=dict(projection_worker_jobs=60,row_worker_join_us=2000,projection_worker_join_us=3000)
    sv=dict(ready=False,pending=False,restored=False,verified_writes=0,error=0)
    out=dict(zip(("cavern-research-status","cavern-gouraud-profile","cavern-raster","cavern-strip-profile","roofed-lab-memory","roofed-lab-stages","cavern-research-save"),(s,g,r,p,m,w,sv)))
    if scene=="crystal-run":out["cavern-interlace"]=dict(last_field=-1,requested=False,pixels=76800,field_failures=0)
    if arm!="scalar":out["cavern-empty-prefix"]=dict(logical_events=1275608,scalar_events=359112,prefix_events=916496)
    return out
def captures(scene="crystal-run",case="A64",order="ABBA",factor=.9):
    out=[]
    for i,tag in enumerate(order):
        arm="empty" if tag=="A" else c.SELECTED[scene]
        items=[{"query_s":j*3.1+3,"received_s":j*3.1+3.2,"status":snapshot(j*8+1,arm,scene,case,1 if tag=="A" else factor),"raw":[]} for j in range(c.WARMUPS+c.RETAINED)]
        proof=dict(scene=scene,arm=arm,app_sha256=c.APP_HASH[scene,arm],board_token="fixture",port="TEST",full_before_sha256="fixture",protected_sha256="fixture",kit_sha256=c.KIT_SHA,source_sha256=c.SOURCE_SHA)
        out.append(dict(kind="owner-local-sampled-status",scene=scene,case=case,order=order,block=i,arm=arm,arm_proof=proof,warmups=c.WARMUPS,retained=c.RETAINED,quiet_seconds=c.QUIET,capture_complete=True,items=items))
    return out

class Test(unittest.TestCase):
    def test_actual_partition(self):self.assertEqual(c.sha(table()),c.TABLE_SHA)
    def test_kit(self):
        p=os.environ["ROOFED_KIT"];self.assertEqual(len(c.kit(p)),15)
    def test_bad_kit(self):
        with tempfile.TemporaryDirectory() as d:
            p=Path(d)/"bad.zip";p.write_bytes(b"not package")
            with self.assertRaises(ValueError):c.kit(p)
    def test_raw_dump_length(self):
        with tempfile.TemporaryDirectory() as d:
            p=Path(d)/"short.bin";p.write_bytes(b"x")
            with self.assertRaises(ValueError):c.full_dump(p)
    def test_historical(self):self.assertEqual(c.historical(os.environ["ROOFED_HISTORY"])["quiet_replay"]["quiet40-a"]["period_us"],354000)
    def test_all_scenes_and_orders(self):
        for scene,cases in c.CASES.items():
            for case in cases:
                for order in ("ABBA","BAAB"):
                    z=c.analyze(captures(scene,case,order));self.assertEqual(z["samples_per_arm"],40)
                    self.assertEqual(z["stationary_performance_screen"],"PASS")
                    self.assertIn("HOLD",z["physical_admission"])
    def test_regression(self):self.assertEqual(c.analyze(captures(factor=1.2))["stationary_performance_screen"],"HOLD")
    def test_wrong_pose(self):
        q=snapshot();q["cavern-research-status"]["pitch"]=0
        with self.assertRaisesRegex(ValueError,"pose"):c.validate_snapshot(q,"crystal-run","empty","A64")
    def test_wrong_geometry(self):
        q=snapshot();q["cavern-gouraud-profile"]["geometry_presented"]=0
        with self.assertRaises(ValueError):c.validate_snapshot(q,"crystal-run","empty","A64")
    def test_wrong_raster(self):
        q=snapshot();q["cavern-raster"]["samples"]=19200
        with self.assertRaises(ValueError):c.validate_snapshot(q,"crystal-run","empty","A64")
    def test_wrong_clock(self):
        q=snapshot();q["roofed-lab-memory"]["display_hz"]=80000000
        with self.assertRaises(ValueError):c.validate_snapshot(q,"crystal-run","empty","A64")
    def test_missing_group(self):
        q=snapshot();del q["roofed-lab-memory"]
        with self.assertRaises(ValueError):c.validate_snapshot(q,"crystal-run","empty","A64")
    def test_mixed_frame(self):
        q=snapshot();q["cavern-raster"]["projection_us"]+=1
        with self.assertRaises(ValueError):c.validate_snapshot(q,"crystal-run","empty","A64")
    def test_duplicate_frame(self):
        z=captures();z[0]["items"][5]["status"]["cavern-research-status"]["frames"]=z[0]["items"][4]["status"]["cavern-research-status"]["frames"]
        with self.assertRaises(ValueError):c.analyze(z)
    def test_quiet_violation(self):
        z=captures();z[0]["items"][4]["query_s"]=z[0]["items"][3]["received_s"]+.2
        with self.assertRaises(ValueError):c.analyze(z)
    def test_wrong_app_even_same_source(self):
        z=captures();z[1]["arm_proof"]["app_sha256"]=c.APP_HASH["crystal-run","empty"]
        with self.assertRaises(ValueError):c.analyze(z)
    def test_wrong_board(self):
        z=captures();z[1]["arm_proof"]["board_token"]="other"
        with self.assertRaises(ValueError):c.analyze(z)
    def test_missing_window(self):
        with self.assertRaises(ValueError):c.analyze(captures()[:-1])
    def test_workload_change(self):
        z=captures();z[1]["items"][6]["status"]["cavern-gouraud-profile"]["shape_checks"]+=1
        with self.assertRaises(ValueError):c.analyze(z)
    def test_adverse_drops(self):
        z=captures()
        for i,x in enumerate(z[1]["items"]):x["status"]["cavern-research-status"]["input_drops"]=i
        self.assertEqual(c.analyze(z)["stationary_performance_screen"],"HOLD")
    def test_counter_reset(self):
        z=captures();z[0]["items"][5]["status"]["cavern-research-status"]["dropped_ticks"]=9
        with self.assertRaises(ValueError):c.analyze(z)
    def test_duplicate_json(self):
        with self.assertRaises(ValueError):c.decode_json('{"x":1,"x":2}')
    def test_nonfinite_json(self):
        with self.assertRaises(ValueError):c.decode_json('{"x":NaN}')
    def test_no_overwrite(self):
        with tempfile.TemporaryDirectory() as d:
            p=Path(d)/"test.json";c.save(p,{"old":1})
            with self.assertRaises(FileExistsError):c.save(p,{"new":1})
            self.assertEqual(c.load(p),{"old":1})
    def test_real_images_extent(self):
        for b,r,s in c.kit(os.environ["ROOFED_KIT"]).values():
            self.assertEqual(c.image_extent(b),len(b))
        bad=bytearray(b);bad[-1]^=1
        with self.assertRaises(ValueError):c.image_extent(bad)
    def test_boot_log(self):
        with tempfile.TemporaryDirectory() as d:
            p=Path(d)/"boot.log";p.write_text("source only")
            with self.assertRaises(ValueError):c.boot_evidence(p,c.SOURCE_SHA)
            p.write_text('I boot: Loaded app from partition at offset 0x10000\n'+json.dumps({"type":"cavern-source","sha256":c.SOURCE_SHA},separators=(",",":"))+'\n')
            self.assertTrue(c.boot_evidence(p,c.SOURCE_SHA))
    def test_fake_query(self):
        class Clock:
            now=0
            def sleep(self,v):self.now+=v
            def time(self):return self.now
        clock=Clock();n=0
        def query():
            nonlocal n
            n+=1;clock.now+=.2
            return snapshot(n*8),[]
        rs=c.capture_window(query,"crystal-run","empty","A64",clock.time,clock.sleep)
        self.assertEqual(len(rs),23);self.assertGreater(clock.now,64)
if __name__=="__main__":unittest.main(verbosity=2)
