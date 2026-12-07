"""Verify and persist action references explicitly after struct-array assignment."""
from pathlib import Path
import json,unreal
root=Path(unreal.Paths.project_dir()).resolve();lib=unreal.EditorAssetLibrary;b=lib.load_asset('/Game/Pigsty/Data/DA_Balance');records=list(b.invaders)
rows=json.loads((root/'Saved/Validation/mixamo_import.json').read_text());slots=['02_farmhand','03_runner','04_heavy','05_captain','10_priest','11_slinger']
for i,r in enumerate(records):
 unreal.log('BEFORE '+str(r.kind)+' '+str({key:str(r.get_editor_property(key)) for key in ['walk','run','attack','block','block_alt']}))
 for row in rows:
  if row['slot']==slots[i]:r.set_editor_property(row['property'],lib.load_asset(row['clip']))
 records[i]=r
b.set_editor_property('invaders',records);lib.save_loaded_asset(b,False)
for r in b.invaders:unreal.log('AFTER '+str(r.kind)+' '+str({key:str(r.get_editor_property(key)) for key in ['walk','run','attack','block','block_alt']}))
unreal.log('PIGSTY_BINDINGS_PERSISTED')
