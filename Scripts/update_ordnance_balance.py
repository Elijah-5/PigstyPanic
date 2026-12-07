"""Apply corn/mortar numeric stages only, preserving every supplied art/rig binding."""
from pathlib import Path
import json,unreal
root=Path(unreal.Paths.project_dir()).resolve();lib=unreal.EditorAssetLibrary;b=lib.load_asset('/Game/Pigsty/Data/DA_Balance');fresh=unreal.get_default_object(unreal.PigstyBalance)
fields=['damage','interval','range','health','radius','production','production_interval','slow','sting_dps','heal_cut','targets','ignore_armor','thorns','collection_range','self_repair','heal_fraction','mid_damage','edge_damage','vulnerability','effect_duration','vortex_interval','vortex_duration','nuclear_chance','nuclear_damage','nuclear_radius','nuclear_delay','taunt_duration','block_chance','reflect_chance','protection_range','guard_interval','repel_distance','repel_interval','briar_vulnerability','briar_duration','fatigue_max_stacks','beam_dps','beam_charge_interval','burst_count','burst_gap','cluster_count','cluster_damage','super_chance','super_damage','super_radius','super_delay']
stages=['tier_two','branch_a','branch_b','tier_four_a','tier_four','tier_five_a','tier_five'];targets=[unreal.DefenseKind.CORN_LAUNCHER,unreal.DefenseKind.PUMPKIN_MORTAR]
def path(o):return o.get_path_name() if o else None
def snap(s):return {p:({k:list(getattr(getattr(s,p),k)) if k=='beam_dps' else getattr(getattr(s,p),k) for k in fields}) for p in stages}
def bindings():
 return {'defenses':[{k:path(getattr(s,k)) for k in ['mesh','base_mesh','branch_a_accessory','branch_b_accessory','tier_four_accessory','tier_four_a_accessory']} for s in b.defenses],'enemies':[{k:path(getattr(s,k)) for k in ['mesh','static_mesh','idle','walk','run','attack','block','block_alt','skill']} for s in b.invaders],'maps':[[[(p.x,p.y) for p in r.corners] for r in m.routes] for m in b.maps]}
art=bindings();other={str(s.kind):snap(s) for s in b.defenses if s.kind not in targets};before={str(s.kind):{'base_damage':s.damage,'stages':snap(s)} for s in b.defenses if s.kind in targets};records=list(b.defenses)
for s in records:
 if s.kind not in targets:continue
 f=next(x for x in fresh.defenses if x.kind==s.kind)
 for p in stages+['damage','fire_interval','upgraded_fire_interval','range','max_health','upgraded_health','evolution_a_cost','evolution_cost','ascension_a_cost','ascension_cost','evolution_unlock_level','evolution_b_unlock_level','ascension_unlock_level']:
  s.set_editor_property(p,f.get_editor_property(p))
b.defenses=records
assert bindings()==art,'Art, animation or map binding changed'
assert {str(s.kind):snap(s) for s in b.defenses if s.kind not in targets}==other,'Unrelated tower changed'
lib.save_loaded_asset(b,False)
after={str(s.kind):{'base_damage':s.damage,'stages':snap(s)} for s in b.defenses if s.kind in targets};(root/'Saved/Validation/ordnance_balance_import.json').write_text(json.dumps({'before':before,'after':after,'art_and_rig_bindings_preserved':True,'unrelated_towers_and_maps_preserved':True},indent=2)+'\n');unreal.log('PIGSTY_ORDNANCE_BALANCE_READY')
