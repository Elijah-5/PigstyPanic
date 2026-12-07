#!/usr/bin/env python3
"""Record delivered source assets without counting historical images as new model slots."""
import hashlib
import json
from pathlib import Path
import wave
import struct

ROOT = Path(__file__).resolve().parents[1]
NAMES = {"01_pig": "小猪 Daisy", "02_farmhand": "普通农夫", "03_runner": "快速跑者",
         "04_heavy": "重装铁匠", "05_captain": "鼓舞队长", "06_pigsty": "猪圈",
         "07_corn_launcher": "玉米炮", "08_pumpkin_mortar": "南瓜炮", "09_corn_patch": "玉米田", "10_priest":"牧师", "11_slinger":"投石手", "12_mud_sprinkler":"泥浆喷洒器", "13_beehive":"蜂箱", "14_bee":"独立蜜蜂"}

def record(path):
    return {"file": path.relative_to(ROOT).as_posix(), "bytes": path.stat().st_size,
            "sha256": hashlib.sha256(path.read_bytes()).hexdigest()}

def main():
    sources = json.loads((ROOT / "SourceArt/Incoming/archive_sources.json").read_text())
    bindings = json.loads((ROOT / "SourceArt/Incoming/bindings.json").read_text())["models"]
    models = []
    for source in sources:
        slot = source["slot"]
        models.append({"slot": slot, "name": NAMES[slot], "origin": "User-generated Meshy export",
                       "archive": source["archive"], "archive_sha256": source["sha256"],
                       "triangles": sum(g.get("triangles", 0) for g in source["metrics"]["geometry"]),
                       "source_has_skin": source["metrics"]["has_skin"],
                       "runtime_rigged": bindings[slot].get("rigged",False),
                       "runtime_animations": bindings[slot].get("animations",{}),
                       "animation_stacks": source["metrics"]["animation_stacks"],
                       "height_cm": bindings[slot]["height_cm"],
                       "sources": [record(ROOT / "SourceArt/Incoming" / slot / f) for f in source["files"]]})
    images = []
    for path in sorted((ROOT / "SourceArt/Meshy").rglob("*.png")):
        images.append({**record(path), "origin": "Built-in imagegen", "current_model_reference": path.name == "main.png",
                       "slot": path.parent.name, "shipped_in_game": False})
    accessories=[{**record(p),'origin':'Built-in imagegen','shipped_in_game':False,'optional_model_reference':True,'current':p.stem.endswith('-v2'),'prompt':p.with_suffix('.prompt.txt').relative_to(ROOT).as_posix()} for p in sorted((ROOT/'SourceArt/Accessories').rglob('*.png'))]
    prompts = [record(p) for p in sorted((ROOT / "SourceArt/Meshy").rglob("*.txt"))]
    ui_images=[]
    for path in sorted((ROOT / "SourceArt/UI").glob("*.png")):
        header=path.read_bytes()[:26]
        width,height=struct.unpack('>II',header[16:24])
        ui_images.append({**record(path),"origin":"Built-in imagegen","shipped_in_game":True,
                          "width":width,"height":height,"alpha":header[25] in (4,6),
                          "max_runtime_size":2048 if path.stem=="FarmMenu" else 1536 if path.stem=='SpecialtyStatusAtlas' else 128 if path.stem in ('ShieldMini','StarMini') else 512,"prompt":path.with_suffix('.prompt.txt').relative_to(ROOT).as_posix()})
    fx_images=[{**record(p),"origin":"Built-in imagegen","prompt":p.with_suffix('.prompt.txt').relative_to(ROOT).as_posix(),"shipped_in_game":True} for p in sorted((ROOT/'SourceArt/FX').glob('*.png'))]
    action_report=json.loads((ROOT/'Saved/Validation/mixamo_import.json').read_text()) if (ROOT/'Saved/Validation/mixamo_import.json').exists() else []
    for model in models:
        model['retargeted_runtime_actions']=[r for r in action_report if r['slot']==model['slot']]
        if model['retargeted_runtime_actions'] and (ROOT/'Saved/Validation/meshy_full_import.json').exists():model['runtime_bones']=73;model['source_bones']=72;model['active_binding']='Supplied full Meshy hierarchy; farmhand retains supplied weights, other humanoids receive transferred source skin; original action amplitude.'
    audio = []
    for path in sorted((ROOT / "SourceArt/Audio").glob("*.wav")):
        with wave.open(str(path)) as sound:
            audio.append({**record(path), "origin": "Original procedural synthesis; no external samples",
                          "seconds": round(sound.getnframes() / sound.getframerate(), 3),
                          "sample_rate": sound.getframerate(), "channels": sound.getnchannels(),
                          "bits": 8 * sound.getsampwidth(),
                          "usage": "spare" if path.stem == "hit" else "runtime"})
    accessory_models=[]
    for slot,name in [('15_bee_crown','Honeywing Crown'),('16_mud_healing','Lotus healing attachment')]:
        folder=ROOT/'SourceArt/Incoming'/slot
        if (folder/'source.json').exists():
            info=json.loads((folder/'source.json').read_text())
            report_name='bee_crown_import.json' if slot=='15_bee_crown' else 'healing_accessory_import.json'
            accessory_models.append({'slot':slot,'name':name,'origin':'User-supplied Meshy export','source':info,'runtime':json.loads((ROOT/'Saved/Validation'/report_name).read_text()) if (ROOT/'Saved/Validation'/report_name).exists() else {},'sources':[record(p) for p in sorted(folder.glob('*')) if p.is_file()]})
    manifest = {"original_model_budget":8,"user_authorized_existing_expansion":6,"model_budget":14, "delivered_model_slots":len(models),
                "models": models, "ai_reference_images": images, "accessory_reference_images":accessories, "current_optional_accessory_model_budget":2, "accessory_models":accessory_models, "total_authorized_model_budget":16, "delivered_total_models":len(models)+len(accessory_models), "healing_bottle_derived_model_budget":0, "queen_blink":json.loads((ROOT/"Saved/Validation/queen_blink_assets.json").read_text()) if (ROOT/"Saved/Validation/queen_blink_assets.json").exists() else {}, "image_prompts": prompts,
                "ai_ui_images":ui_images,"ai_fx_images":fx_images,"fx_materials":["M_FX","M_Ring","M_Beam","M_HealCross"],
                "user_animation_sources":"SourceArt/AnimationSource",
                "audio": audio, "runtime_materials": ["M_Farm", "M_Sky"] + ["M_" + s for s in NAMES],
                "textures": {"count": 56, "maps_per_model": ["base", "normal", "roughness", "metallic"], "max_runtime_size": 2048,"default_max_size":1024,"humanoid_base_color_max_size":2048},
                "external_cc0_models_used": [],
                "animation_status": "Six low-poly humanoids use the full supplied 72-bone hierarchy and 36 original-amplitude clips: Stand and Chat, walk, run, attack, Block8 and Block10. Only net horizontal clip drift is removed; cyclic hip sway is retained. Pig remains static with procedural bob. Towers have aim/recoil and crop growth/harvest motion.",
                "derived_models": json.loads((ROOT/"Saved/Validation/derived_models.json").read_text()) if (ROOT/"Saved/Validation/derived_models.json").exists() else {},
                "high_reference": {"file":"SourceArt/Reference/BlacksmithHigh/source.json","triangles":1040776,"runtime":False},
                "license_note": "Meshy exports are user-supplied. Do not label them CC0. Engine basic shapes and fonts remain subject to their respective engine licenses."}
    staged_models = []
    for path in sorted((ROOT/'SourceArt/Derived').glob('*/asset.json')):
        staged = json.loads(path.read_text())
        if not staged.get('runtime_bound', True):
            staged_models.append(staged)
    manifest['staged_additional_models'] = staged_models
    (ROOT / "SourceArt/assets.json").write_text(json.dumps(manifest, ensure_ascii=False, indent=2) + "\n")
    print(f"Catalogued {len(models)} base models + {len(accessory_models)} accessories, {len(images)} references, {len(ui_images)} UI images, {len(fx_images)} FX textures, {len(audio)} WAVs.")

if __name__ == "__main__": main()
