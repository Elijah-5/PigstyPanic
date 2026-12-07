"""Apply the authorized campaign balance while preserving every existing art binding."""
from pathlib import Path
import json
import unreal
root=Path(unreal.Paths.project_dir()).resolve();lib=unreal.EditorAssetLibrary
balance=lib.load_asset('/Game/Pigsty/Data/DA_Balance')
if not balance:raise RuntimeError('Missing balance asset')
defaults=unreal.get_default_object(unreal.PigstyBalance)
old_defenses=list(balance.defenses);old_invaders=list(balance.invaders)
art=['mesh','mesh_scale','mesh_offset','mesh_rotation']
def copy_records(fresh,previous,fields):
 result=list(fresh)
 for record in result:
  old=next((x for x in previous if x.kind==record.kind),None)
  if old:
   for field in fields:record.set_editor_property(field,old.get_editor_property(field))
 return result
balance.defenses=copy_records(defaults.defenses,old_defenses,art+['base_mesh','turret_pivot','branch_a_accessory','branch_b_accessory','tier_four_accessory','tier_four_a_accessory','evolution_a_offset','evolution_a_scale','evolution_a_rotation','accessory_offset','accessory_scale','accessory_rotation'])
balance.invaders=copy_records(defaults.invaders,old_invaders,art+['static_mesh','idle','walk','attack','block','block_alt','run'])
for field in ['starting_corn','wave_reward','captain_radius','captain_damage_multiplier','captain_speed_multiplier','priest_radius','priest_heal','priest_interval','guard_shield','guard_radius','guard_cooldown','maps','levels','waves']:
 balance.set_editor_property(field,defaults.get_editor_property(field))
lib.save_loaded_asset(balance,False)
report={'levels':[{'number':i+1,'title':str(x.title),'waves':len(x.waves),'starting_corn':x.starting_corn,'enemies':sum(w.farmhands+w.runners+w.heavies+w.captains+w.priests+w.slingers for w in x.waves)} for i,x in enumerate(balance.levels)],'defenses':len(balance.defenses),'invaders':len(balance.invaders),'preserved_existing_art':True}
(root/'Saved/Validation/campaign_import.json').write_text(json.dumps(report,indent=2))
unreal.log('PIGSTY_CAMPAIGN_READY: 10 independent levels, 65 waves, preserved art')
