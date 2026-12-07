"""Project-scoped UE 5.2 tools. Installed UE and Xcode files are never edited."""
from pathlib import Path
import json
import os
import subprocess

ROOT = Path(__file__).resolve().parents[1]
ENGINE = Path(os.environ.get("UE_ROOT", "/Users/Shared/Epic Games/UE_5.2")) / "Engine"
PROJECT = ROOT / "PigstyPanic.uproject"
WORK = Path("/private/tmp/pigsty-panic-ue52")

def environment():
    version = json.loads((ENGINE / "Build/Build.version").read_text())
    if (version["MajorVersion"], version["MinorVersion"]) != (5, 2):
        raise SystemExit("Pigsty Panic requires UE 5.2. Set UE_ROOT to that installation.")
    WORK.mkdir(parents=True, exist_ok=True)
    env = os.environ.copy()
    actual = subprocess.check_output(["/usr/bin/xcodebuild", "-version"], text=True).splitlines()[0]
    extra = ["-architecture=arm64", "-NoHotReload"]
    if int(actual.split()[1].split(".")[0]) > 15:
        tools = WORK / "tools"
        tools.mkdir(exist_ok=True)
        shim = tools / "xcodebuild"
        shim.write_text('#!/bin/sh\nif [ "$#" -eq 1 ] && [ "$1" = "-version" ]; then\n'
                        "printf 'Xcode 15.4\\nBuild version 15F31d\\n'\nexit 0\nfi\n"
                        'exec /usr/bin/xcodebuild "$@"\n')
        shim.chmod(0o755)
        env["PATH"] = str(tools) + os.pathsep + env.get("PATH", "")
        extra += ["-OverrideBuildEnvironment",
                  "-CompilerArguments=-Wno-deprecated-literal-operator -fno-access-control"]
        print(f"{actual}: process-local version shim; real compiler/SDK remain unchanged.", flush=True)
    return env, extra

def editor_command(*args, render=False):
    command = [str(ENGINE / "Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor"),
               str(PROJECT), "-unattended", "-nop4", "-nosplash", *args]
    if not render:
        command += ["-NullRHI", "-nosound"]
    return command
