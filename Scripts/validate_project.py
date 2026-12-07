#!/usr/bin/env python3
"""Run actual UE gameplay scenarios and check JSON evidence, optionally against the packaged app."""
import argparse
import hashlib
import json
from pathlib import Path
import subprocess
import re
from ue_tools import ROOT, WORK, editor_command, environment

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("scenarios", nargs="*", default=["frontend-rules"])
    parser.add_argument("--packaged", type=Path)
    parser.add_argument("--render", action="store_true")
    parser.add_argument("--visible", action="store_true", help="Use a visible native window for fullscreen/input checks; requires --render")
    parser.add_argument("--audio", action="store_true", help="Enable sound during an explicit listening check")
    parser.add_argument("--size", default="1600x1000", help="Rendered viewport WIDTHxHEIGHT")
    parser.add_argument("--level",type=int)
    parser.add_argument("--strategy",choices=["A","B"])
    parser.add_argument("--all-unlocks",action="store_true")
    args = parser.parse_args()
    if args.visible and not args.render: parser.error("--visible requires --render")
    if not re.fullmatch(r"[1-9][0-9]{2,3}x[1-9][0-9]{2,3}",args.size): parser.error("--size must be WIDTHxHEIGHT")
    width,height=map(int,args.size.split('x'))
    if "stress" in args.scenarios and not args.render:
        parser.error("stress requires --render to measure actual rendered frame time")
    env, _ = environment()
    results = []
    destination = ROOT / "Saved/Validation"
    destination.mkdir(parents=True, exist_ok=True)
    for scenario in args.scenarios:
        tag = ("packaged-" if args.packaged else "") + scenario
        suffix = "-" + args.size if args.render and args.size!="1600x1000" else ""
        tag += ("-L"+str(args.level) if args.level else "")+("-"+args.strategy if args.strategy else "")+suffix
        report = destination / (tag + ".json")
        log = WORK / (tag + ".log")
        if report.exists(): report.unlink()
        flags = ["-game", "-PigstySmoke=" + scenario, "-PigstyReport=" + str(report),
                 "-abslog=" + str(log), "-UserDir=" + str(WORK / (tag + "-profile")),
                 "-NoVSync", "-NoSplash"]
        if args.level:flags.append("-PigstyLevel="+str(args.level))
        if args.strategy:flags.append("-PigstyStrategy="+str(0 if args.strategy=="A" else 1))
        if args.all_unlocks:flags.append("-PigstyAllUnlocks")
        if not args.audio: flags.append("-NoSound")
        if args.render:
            screenshot = {"models":"Models","props":"Props","prepare":"Prepare","forecast":"Forecast","harvest":"Harvest","menu":"Menu","specialties":"Specialties","supports":"Supports","inspect-priest":"InspectPriest","inspect-guard":"InspectGuard","inspect-slinger":"InspectSlinger"}.get(scenario,"Farm") + suffix + ".png"
            if not args.visible: flags.append("-RenderOffscreen")
            flags += ["-Windowed", "-ResX="+str(width), "-ResY="+str(height), "-ForceRes", "-PigstyScreenshot=" + str(destination / screenshot)]
        else:
            flags += ["-UseFixedTimeStep", "-FPS=30"]
        if args.packaged:
            executable = args.packaged / "Contents/MacOS/PigstyPanic"
            tested_hash = hashlib.sha256(executable.read_bytes()).hexdigest()
            command = [str(executable), *flags]
            if not args.render: command.append("-NullRHI")
        else:
            command = editor_command("/Game/Maps/Farm", *flags, render=args.render)
        print("Running", tag, "—", log, flush=True)
        try:
            result = subprocess.run(command, cwd=ROOT, env=env, stdout=subprocess.DEVNULL,
                                    stderr=subprocess.STDOUT, timeout=600)
        except subprocess.TimeoutExpired:
            print("TIMEOUT:", tag); results.append(False); continue
        if not report.exists():
            print("No report, exit code", result.returncode)
            if log.exists(): print("\n".join(log.read_text(errors="replace").splitlines()[-35:]))
            results.append(False); continue
        data = json.loads(report.read_text())
        if args.packaged:
            assert hashlib.sha256(executable.read_bytes()).hexdigest()==tested_hash, 'App changed during validation'
            data.update(tested_executable=str(executable.resolve()), tested_executable_sha256=tested_hash,
                        process_exit_code=result.returncode, rendered=args.render, viewport=args.size)
            report.write_text(json.dumps(data,indent=2)+'\n')
        print(tag, "PASS" if data["passed"] else "FAIL", "checks:", len(data["checks"]),
              "simulated seconds:", round(data["simulated_seconds"], 2))
        for failure in data["failures"]: print("  FAIL:", failure)
        results.append(data["passed"] and result.returncode == 0)
    raise SystemExit(0 if results and all(results) else 1)

if __name__ == "__main__": main()
