#!/usr/bin/env python3
"""Stage explicitly supplied Meshy ZIP files, deduplicate, inspect and update the explicitly provided model manifest."""
import argparse
import hashlib
import json
from pathlib import Path
import shutil
import zipfile
from inspect_fbx import inspect

ROOT = Path(__file__).resolve().parents[1]
SLOTS = {
    "daisy_the_happy_pig": ("01_pig", 65, -90),
    "sunlit_apron_boy": ("02_farmhand", 160, -90),
    "orange_headband_hero": ("03_runner", 155, -90),
    "brave_little_blacksmith": ("04_heavy", 175, -90),
    "sunstone_squire": ("05_captain", 165, -90),
    "little_pig_barn": ("06_pigsty", 300, 0),
    "cob_cannon": ("07_corn_launcher", 150, 180),
    "pumpkin_cannon": ("08_pumpkin_mortar", 150, -90),
    "sunny_bumblejoy": ("14_bee",32,-90),
    "teal_topped_steam_barrel": ("12_mud_sprinkler",150,0),
    "golden_honey_hive": ("13_beehive",150,-90),
    "solar_champion": ("10_priest",165,-90),
    "brave_village_adventurer": ("11_slinger",160,-90),
    "corn_patch_diorama": ("09_corn_patch", 140, 0),
}

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("archives", type=Path, nargs="+")
    args = parser.parse_args()
    incoming = ROOT / "SourceArt/Incoming"
    incoming.mkdir(parents=True, exist_ok=True)
    source_file = incoming / "archive_sources.json"
    records = json.loads(source_file.read_text()) if source_file.exists() else []
    bindings_file = incoming / "bindings.json"
    bindings = json.loads(bindings_file.read_text()) if bindings_file.exists() else {"models": {}}
    for archive in args.archives:
        key = next((key for key in SLOTS if key in archive.name.lower()), None)
        if not key: raise SystemExit(f"No budgeted slot mapping for {archive.name}")
        slot, height, yaw = SLOTS[key]
        sha = hashlib.sha256(archive.read_bytes()).hexdigest()
        old = next((record for record in records if record["slot"] == slot), None)
        folder = incoming / slot
        with zipfile.ZipFile(archive) as zipped:
            files = [item for item in zipped.infolist() if not item.is_dir() and Path(item.filename).suffix.lower() in
                     {".fbx", ".png", ".jpg", ".jpeg", ".tga", ".json"}]
            meshes = [item for item in files if Path(item.filename).suffix.lower() == ".fbx"]
            if len(meshes) != 1: raise SystemExit(f"{slot}: expected exactly one base FBX in the texture archive.")
            if sum(item.file_size for item in files) > 512 * 1024 * 1024: raise SystemExit("Archive exceeds the source-asset size limit.")
            for item in files:
                path = Path(item.filename)
                if path.is_absolute() or ".." in path.parts: raise SystemExit("Invalid archive path.")
            if not old or old["sha256"] != sha:
                if folder.exists() and old:
                    history = incoming / ".history" / slot / old["sha256"]
                    if not history.exists(): shutil.copytree(folder, history)
                folder.mkdir(parents=True, exist_ok=True)
                for item in files: (folder / Path(item.filename).name).write_bytes(zipped.read(item))
                print("RECEIVED", slot, archive.name)
            else: print("UNCHANGED", slot)
            file = folder / Path(meshes[0].filename).name
            metrics = inspect(file)
            record = {"slot": slot, "archive": str(archive.resolve()), "sha256": sha,
                      "file": file.name, "files": [Path(item.filename).name for item in files], "metrics": metrics}
            records = [record_ for record_ in records if record_["slot"] != slot] + [record]
            entry = bindings["models"].get(slot, {})
            entry.update({"file": file.name, "rigged": metrics.get("has_skin", False),
                          "height_cm": entry.get("height_cm", height), "yaw": entry.get("yaw", yaw),
                          "animations": entry.get("animations", {})})
            bindings["models"][slot] = entry
    records.sort(key=lambda record: record["slot"])
    source_file.write_text(json.dumps(records, ensure_ascii=False, indent=2))
    bindings_file.write_text(json.dumps(bindings, ensure_ascii=False, indent=2))
    destination = ROOT / "Saved/Validation"
    destination.mkdir(parents=True, exist_ok=True)
    (destination / "model_sources.json").write_text(json.dumps([
        {**record["metrics"], "slot": record["slot"]} for record in records], indent=2))
    print(f"Unique model slots received: {len(records)} / {len(SLOTS)}")
    print("Still missing:", ", ".join(slot for slot, _, _ in SLOTS.values() if slot not in bindings["models"]) or "none")

if __name__ == "__main__": main()
