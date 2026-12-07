#!/usr/bin/env python3
"""Execute an asset authoring script in UE, with explicit errors and isolated logs."""
import argparse
import subprocess
from pathlib import Path
from ue_tools import ROOT, WORK, editor_command, environment

def main():
    p = argparse.ArgumentParser()
    p.add_argument("script", type=Path)
    p.add_argument("--slots",nargs='+')
    args = p.parse_args()
    env, _ = environment()
    if args.slots: env['PIGSTY_IMPORT_SLOTS']=','.join(args.slots)
    log = WORK / (args.script.stem + ".log")
    command = editor_command("-run=pythonscript", "-script=" + str(args.script.resolve()), "-abslog=" + str(log))
    result = subprocess.run(command, cwd=ROOT, env=env, stdout=subprocess.DEVNULL, stderr=subprocess.STDOUT)
    content = log.read_text(errors="replace") if log.exists() else "Editor did not create a log."
    for line in content.splitlines():
        if any(token in line for token in ("LogPython:", "Error:", "Fatal error")):
            print(line)
    print("Log:", log)
    if result.returncode or "LogPython: Error:" in content or "Fatal error" in content:
        raise SystemExit(result.returncode or 1)

if __name__ == "__main__":
    main()
