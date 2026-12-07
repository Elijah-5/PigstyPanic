#!/usr/bin/env python3
"""Build, cook, archive and ad-hoc sign a local Mac coursework build."""
import argparse
import hashlib
from pathlib import Path
import os
import plistlib
import shutil
import signal
import subprocess
import time
from ue_tools import ROOT, ENGINE, WORK, PROJECT, environment

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--candidate', action='store_true', help='Separate playable candidate app; never replaces the original')
    parser.add_argument('--skip-cook', action='store_true', help='Reuse previously cooked unchanged assets for a C++-only update')
    parser.add_argument('--full-cook', action='store_true', help='Rebuild all cooked assets and shader libraries after material changes')
    args=parser.parse_args()
    if args.skip_cook and args.full_cook: parser.error('--skip-cook and --full-cook are mutually exclusive')
    env, extra = environment()
    staging = ROOT / ("Build/Mac-Staging-Candidate" if args.candidate else "Build/Mac-Staging")
    output = ROOT / ("Build/BalanceCandidate" if args.candidate else "Build/Mac")
    log = WORK / "package.log"
    # Compiler options live in the project Target.cs; nested quotes in UAT's UbtArgs break paths containing spaces.
    ubt_args = ' '.join(arg for arg in extra if not arg.startswith('-CompilerArguments='))
    command = [str(ENGINE / "Build/BatchFiles/RunUAT.sh"), "BuildCookRun",
               "-project=" + str(PROJECT), "-noP4", "-unattended", "-platform=Mac",
               "-target=PigstyPanic", "-clientconfig=Development", "-build", "-skipcook" if args.skip_cook else "-cook", *([] if args.full_cook else ["-iterativecooking"]), "-stage", "-pak", "-archive",
               "-archivedirectory=" + str(staging), "-nodebuginfo", "-nocompileeditor",
               "-utf8output", "-UbtArgs=" + ubt_args]
    print("Package log:", log, flush=True)
    with log.open("w") as stream:
        process = subprocess.Popen(command, cwd=ROOT, env=env, stdout=stream, stderr=subprocess.STDOUT)
        signing_started = {}
        while process.poll() is None:
            # UE already signs ad-hoc before its optional Developer ID attempt.
            # Bound that optional step inside this process tree; no keychain prompt.
            rows = subprocess.check_output(["ps", "-axo", "pid=,ppid=,args="], text=True).splitlines()
            entries = {}
            for row in rows:
                values = row.strip().split(None, 2)
                if len(values) == 3: entries[int(values[0])] = (int(values[1]), values[2])
            descendants = {process.pid}
            for _ in range(15):
                expanded = descendants | {pid for pid, (parent, _) in entries.items() if parent in descendants}
                if expanded == descendants: break
                descendants = expanded
            for pid in descendants:
                sign_command = entries.get(pid, (0, ""))[1]
                if sign_command.startswith("/usr/bin/codesign ") and "Developer ID Application" in sign_command:
                    since = signing_started.setdefault(pid, time.monotonic())
                    if time.monotonic() - since > 5:
                        try: os.kill(pid, signal.SIGTERM)
                        except ProcessLookupError: pass
            time.sleep(1)
    print("\n".join(log.read_text(errors="replace").splitlines()[-30:]))
    if process.returncode: raise SystemExit(process.returncode)
    app = staging / "PigstyPanic.app"
    if not app.exists(): raise SystemExit("Archive did not produce PigstyPanic.app")
    seed = ROOT / 'Content/SaveSeeds/PigstyCampaign.sav'
    bundled = list(app.rglob('SaveSeeds/PigstyCampaign.sav'))
    if not bundled or any(hashlib.sha256(p.read_bytes()).digest() != hashlib.sha256(seed.read_bytes()).digest() for p in bundled):
        raise SystemExit('Current progress migration seed missing or changed in packaged app')
    # UE 5.2's stock Mac template disables Retina. Match the game's high-DPI
    # setting before signing, so drawing and pointer input use the same units.
    if args.candidate:
        candidate_dir=app / "Contents/UE/PigstyPanic/Config/Balance"
        candidate_dir.mkdir(parents=True,exist_ok=True)
        shutil.copy2(ROOT/'Config/Balance/candidate-v2.json',candidate_dir/'candidate-v2.json')
        (candidate_dir/'active-candidate.txt').write_text('candidate-v2.json\n')
    info_path = app / "Contents/Info.plist"
    with info_path.open("rb") as f: info = plistlib.load(f)
    info["NSHighResolutionCapable"] = True
    info["NSHighResolutionMagnifyAllowed"] = False
    with info_path.open("wb") as f: plistlib.dump(info, f)
    subprocess.run(["/usr/bin/codesign", "--force", "--sign", "-", str(app)], check=True)
    with (app / "Contents/Info.plist").open("rb") as f: binary = plistlib.load(f)["CFBundleExecutable"]
    # A NullRHI launch cannot detect an incomplete cooked Metal shader library.
    subprocess.run([str(app / "Contents/MacOS" / binary), "-RenderOffscreen", "-Windowed", "-ResX=960", "-ResY=600", "-unattended", "-nosound", "-nosplash",
                    "-UserDir=" + str(WORK / "package-startup-profile"), "-ExecCmds=quit",
                    "-abslog=" + str(WORK / "package-startup.log")],
                   stdout=subprocess.DEVNULL, stderr=subprocess.STDOUT, check=True, timeout=90)
    if output.exists(): output.rename(ROOT / "Build" / (("BalanceCandidate-previous-" if args.candidate else "Mac-previous-") + time.strftime("%Y%m%d-%H%M%S")))
    staging.rename(output)
    from build_retention import prune_package_history
    prune_package_history(ROOT)
    print("READY:", output / "PigstyPanic.app")

if __name__ == "__main__": main()
