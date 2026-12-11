#!/usr/bin/env python3
"""Preserve exact already-executed parent review media without rerunning products."""
import argparse, hashlib, io, json, os, pathlib, subprocess, urllib.error, urllib.request, zipfile
class NoRedirect(urllib.request.HTTPRedirectHandler):
    def redirect_request(self, req, fp, code, msg, headers, newurl): return None

def download(artifact):
    api = f"https://api.github.com/repos/techrote/CYD-WANDERER/actions/artifacts/{artifact['id']}/zip"
    req = urllib.request.Request(api, headers={"Authorization":"Bearer "+os.environ["GH_TOKEN"], "Accept":"application/vnd.github+json"})
    try:
        response = urllib.request.build_opener(NoRedirect).open(req, timeout=60)
    except urllib.error.HTTPError as e:
        if e.code not in (301,302,303,307,308): raise
        location=e.headers["Location"]
        assert location.startswith("https://"), "Non-HTTPS artifact redirect"
        # No GitHub credential is attached to the storage request.
        response=urllib.request.urlopen(location, timeout=60)
    with response:
        data=response.read()
    assert len(data)==artifact["bytes"], (artifact["id"],len(data))
    assert hashlib.sha256(data).hexdigest()==artifact["sha256"], artifact["id"]
    return data

def main():
    p=argparse.ArgumentParser()
    p.add_argument("--inventory",type=pathlib.Path,required=True)
    p.add_argument("--repository",type=pathlib.Path,required=True)
    args=p.parse_args()
    root=args.repository.resolve()
    allowed={".png",".wander",".json",".log"}
    reports=[]
    for artifact in json.loads(args.inventory.read_text()):
        target=pathlib.Path("docs/continuation-004/parent-evidence")/str(artifact["run"])/artifact["name"]
        assert (root/target/"review.json").is_file(), "Only existing executed review directories may be completed"
        entries=[]
        with zipfile.ZipFile(io.BytesIO(download(artifact))) as z:
            assert z.testzip() is None
            names=set()
            for info in z.infolist():
                name=pathlib.PurePosixPath(info.filename)
                assert not name.is_absolute() and ".." not in name.parts and "\\" not in info.filename
                assert info.filename not in names
                names.add(info.filename)
                if info.is_dir() or name.suffix not in allowed: continue
                data=z.read(info)
                dest=root/target/pathlib.Path(*name.parts)
                dest.parent.mkdir(parents=True,exist_ok=True)
                if dest.exists():
                    assert dest.read_bytes()==data, "Existing immutable evidence differs: "+str(dest)
                else:
                    dest.write_bytes(data)
                digest=hashlib.sha256(data).hexdigest()
                blob=hashlib.sha1(b"blob "+str(len(data)).encode()+b"\0"+data).hexdigest()
                entries.append({"path":str(target/name),"bytes":len(data),"sha256":digest,"git_blob":blob})
        assert any(e["path"].endswith(".png") for e in entries)
        reports.append({"artifact":artifact,"files":entries})
        subprocess.run(["git","add","-f","--",str(target)],cwd=root,check=True)
        for entry in entries:
            staged=subprocess.check_output(["git","rev-parse",":"+entry["path"]],cwd=root,text=True).strip()
            assert staged==entry["git_blob"], entry["path"]
    receipt={"result":"PASS","scope":"Existing exact hosted outputs; no product rerun or alteration","publication_source":os.environ.get("REVIEW_PUBLICATION_SOURCE"),"physical_acceptance":"NOT RUN","artifacts":reports}
    receipt_path=root/"docs/continuation-004/parent-evidence/MEDIA-PUBLICATION-VERIFICATION.json"
    receipt_path.write_text(json.dumps(receipt,indent=2)+"\n")
    subprocess.run(["git","add","--",str(receipt_path.relative_to(root))],cwd=root,check=True)
    print(json.dumps({"result":"PASS","artifacts":len(reports),"files":sum(len(r["files"]) for r in reports),"png_files":sum(e["path"].endswith(".png") for r in reports for e in r["files"])}))
if __name__=="__main__": main()
