from pathlib import Path
import json,shutil
root=Path(__file__).resolve().parents[1]
report=json.loads((root/'Saved/Validation/derived_models.json').read_text())
p=root/'SourceArt/Incoming/bindings.json';config=json.loads(p.read_text())
for slot,data in report['rigs'].items():
 entry=config['models'][slot];entry.setdefault('texture_file',Path(entry['file']).name)
 folder=root/'SourceArt/Incoming'/slot/'Rigged';folder.mkdir(parents=True,exist_ok=True)
 for source in [data['mesh'],*data['clips'].values()]:shutil.copy2(root/source,folder/Path(source).name)
 entry.update({'file':'Rigged/Humanoid.fbx','rigged':True,'animations':{action:'Rigged/'+Path(file).name for action,file in data['clips'].items()}})
config['models']['09_corn_patch']['height_cm']=140
p.write_text(json.dumps(config,indent=2))
print(f"Staged {len(report['rigs'])} low-poly humanoids and {len(report['rigs'])*3} clips; originals preserved.")
