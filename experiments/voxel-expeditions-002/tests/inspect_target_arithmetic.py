#!/usr/bin/env python3
"""Compile production cores with pinned Xtensa; record assembly and static stack only."""
from pathlib import Path
import argparse, hashlib, json, os, re, subprocess
ROOT=Path(__file__).resolve().parents[1]
parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument("--compiler",type=Path)
parser.add_argument("--output",type=Path,default=ROOT/"build/target-arithmetic")
args=parser.parse_args()
compiler=args.compiler or Path(os.environ.get("PLATFORMIO_CORE_DIR",str(Path.home()/".platformio")))/"packages/toolchain-xtensa-esp32/bin/xtensa-esp32-elf-g++"
compiler=compiler.resolve()
if not compiler.is_file():raise SystemExit("Pinned target compiler is not installed; no target result")
objdump=compiler.with_name("xtensa-esp32-elf-objdump")
nm=compiler.with_name("xtensa-esp32-elf-nm")
out=args.output.resolve();out.mkdir(parents=True,exist_ok=True)
sources=["aviator/aviator.cpp","isometric/isometric.cpp","sideworld/sideworld.cpp"]
if (ROOT/"research/volumetric/cave.cpp").exists():sources.append("research/volumetric/cave.cpp")
inputs={}
for file in ROOT.rglob("*"):
    if not file.is_file() or file.suffix not in (".hpp",".h",".cpp"):continue
    relative=file.relative_to(ROOT)
    if relative.parts[0] not in ("common","aviator","sideworld","isometric","research","vendor"):continue
    if "build" in relative.parts:continue
    inputs[str(relative)]=hashlib.sha256(file.read_bytes()).hexdigest()
inputs[str(Path(__file__).resolve().relative_to(ROOT))]=hashlib.sha256(Path(__file__).read_bytes()).hexdigest()
commands=[];objects={}
for source in sources:
    stem=Path(source).stem
    target=out/(stem+".o")
    command=[str(compiler),"-std=gnu++17","-O2","-fno-fast-math","-ffp-contract=off","-mlongcalls","-fstack-usage",
             "-Ivendor/visions/include","-c",source,"-o",str(target)]
    subprocess.run(command,cwd=ROOT,check=True);commands.append(command)
    disassembly=subprocess.check_output([str(objdump),"-drC",str(target)],text=True)
    symbols=subprocess.check_output([str(nm),"-S","--size-sort","-C",str(target)],text=True)
    undefined=subprocess.check_output([str(nm),"-u","-C",str(target)],text=True)
    (out/(stem+"-disassembly.txt")).write_text(disassembly)
    (out/(stem+"-symbols.txt")).write_text(symbols)
    stack=target.with_suffix(".su")
    objects[source]={"object_sha256":hashlib.sha256(target.read_bytes()).hexdigest(),
                     "object_bytes":target.stat().st_size,"undefined_symbols":undefined.splitlines(),
                     "static_stack":stack.read_text().splitlines() if stack.exists() else []}
    if stem=="aviator":
        functions={}
        for name in ("divideReference","divideReciprocal","projectColumns"):
            match=re.search(r"^[0-9a-f]+ <tangents::aviator::Aviator::"+name+r"\([^\n]*\)>:",disassembly,re.M)
            if not match:raise RuntimeError("Expected arithmetic function absent: "+name)
            end=disassembly.find("\n\n",match.end())
            body=disassembly[match.start():end if end>=0 else len(disassembly)]
            instructions=re.findall(r"^\s*[0-9a-f]+:\s+[0-9a-f]+\s+(\S+)",body,re.M)
            selected=[line for line in symbols.splitlines() if "Aviator::"+name+"(" in line]
            functions[name]={"symbol":selected,"static_instruction_count":len(instructions),
                             "mnemonic_counts":{i:instructions.count(i) for i in sorted(set(instructions))},
                             "disassembly":body}
        objects[source]["arithmetic_functions"]=functions
        if functions["divideReference"]["mnemonic_counts"].get("quos",0)!=1:
            raise RuntimeError("Direct scalar quotient code shape changed; review before reporting feasibility")
after={name:hashlib.sha256((ROOT/name).read_bytes()).hexdigest() for name in inputs}
if after!=inputs:raise RuntimeError("Source changed during target inspection")
report={"result":"PASS","compiler":subprocess.check_output([str(compiler),"--version"],text=True).splitlines()[0],
        "commit":subprocess.check_output(["git","rev-parse","HEAD"],cwd=ROOT,text=True).strip(),
        "source_sha256":inputs,"commands":commands,"objects":objects,
        "flight_narrow_product_bound":{"ray_abs_max":73728,"depth_max_q8":24576,
                                       "product_max":73728*24576,"signed32_max":2147483647,
                                       "scope":"Code-domain bound; runtime parity is checked by flight witnesses"},
        "interpretation":"Reference quotient compiles to actual Xtensa quos. Corrected reciprocal has table/multiply/correction work and remains an explicit comparator. Static instruction counts include both branch alternatives and do not measure executed cycles.",
        "stack_scope":"Per-function compiler frames only, not task-stack high-water or worst-case nested stack.",
        "physical_timing":"NOT RUN","physical_operations":[]}
(out/"report.json").write_text(json.dumps(report,indent=2)+"\n")
print(json.dumps({"result":"PASS","cores":len(sources),"report":str(out/"report.json"),"physical_timing":"NOT RUN"}))

print("TARGET_ARITHMETIC_RECEIPT "+json.dumps({"commit":report["commit"],"compiler":report["compiler"],"flight_narrow_product_bound":report["flight_narrow_product_bound"],"functions":{name:{"symbol":value["symbol"],"static_instruction_count":value["static_instruction_count"],"mnemonic_counts":value["mnemonic_counts"]} for name,value in objects["aviator/aviator.cpp"]["arithmetic_functions"].items()},"physical_timing":"NOT RUN"}))
