"""Serialize authored elite/boss schedules, preserving every existing mesh/material/economy binding."""
from pathlib import Path
import json
import unreal
root=Path(unreal.Paths.project_dir()).resolve();lib=unreal.EditorAssetLibrary
balance=lib.load_asset('/Game/Pigsty/Data/DA_Balance');fresh=unreal.get_default_object(unreal.PigstyBalance)
def path(x):return x.get_path_name() if x else None
def art():return [{k:path(getattr(e,k)) for k in ['mesh','static_mesh','idle','walk','attack','block','block_alt','run']} for e in balance.invaders]
before=art();old=list(balance.levels);stages=list(fresh.levels)
for i,stage in enumerate(stages):
 if i<len(old):stage.starting_corn=old[i].starting_corn;stage.sty_health=old[i].sty_health
balance.levels=stages;balance.waves=stages[0].waves
assert len(stages)==15 and len(balance.invaders)==7
assert art()==before
lib.save_loaded_asset(balance,False)
report={'levels':len(stages),'waves':sum(len(s.waves) for s in stages),'model_bindings_preserved':True,'starting_corn':[s.starting_corn for s in stages],
 'bosses':[{'level':i+1,'wave':j+1,'kind':str(e.kind),'gate':e.lane+1,'after_boss_defeats':e.after_boss_defeats} for i,s in enumerate(stages) for j,w in enumerate(s.waves) for e in w.spawns if e.tier==5]}
(root/'Saved/Validation/elite_campaign_import.json').write_text(json.dumps(report,indent=2)+'\n')
unreal.log('PIGSTY_ELITE_CAMPAIGN_READY '+json.dumps(report))
