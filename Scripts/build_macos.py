#!/usr/bin/env python3
"""Compile the runtime plugin in an isolated content-only UE host."""
from pathlib import Path
import json
import shutil
import subprocess
from ue_tools import ROOT, ENGINE, WORK, environment

def main():
    env, extra = environment()
    config_cache=WORK/"XmlConfigCache.bin"
    installed_cache=Path.home()/"Library/Application Support/Epic/UnrealEngine/XmlConfigCache-+Users+Shared+Epic Games+UE_5.2.bin"
    if installed_cache.exists():shutil.copy2(installed_cache,config_cache)
    host = WORK / "HostProject"
    source = ROOT / "Plugins/PigstyGameplay"
    plugin = host / "Plugins/PigstyGameplay"
    shutil.copytree(source, plugin, dirs_exist_ok=True,
                    ignore=shutil.ignore_patterns("Intermediate", "Binaries", ".DS_Store"))
    for file in (plugin / "Source").rglob("*"):
        if file.is_file() and not (source / file.relative_to(plugin)).exists():
            file.unlink()
    (host / "HostProject.uproject").write_text(json.dumps({"FileVersion": 3,
        "Plugins": [{"Name": "PigstyGameplay", "Enabled": True}]}))
    command = [str(ENGINE / "Build/BatchFiles/Mac/Build.sh"), "UnrealEditor", "Mac", "Development",
               "-Project=" + str(host / "HostProject.uproject"), "-noubtmakefiles", "-XmlConfigCache="+str(WORK/"XmlConfigCache.bin"),
               "-log=" + str(WORK / "build.log"), *extra]
    subprocess.run(command, cwd=ROOT, env=env, check=True)
    binaries = plugin / "Binaries/Mac"
    destination = source / "Binaries/Mac"
    destination.mkdir(parents=True, exist_ok=True)
    modules = json.loads((binaries / "UnrealEditor.modules").read_text())
    for name in [*modules["Modules"].values(), "UnrealEditor.modules"]:
        temporary = destination / (name + ".new")
        shutil.copy2(binaries / name, temporary)
        temporary.replace(destination / name)
    print("Installed plugin:", destination)

if __name__ == "__main__":
    main()
