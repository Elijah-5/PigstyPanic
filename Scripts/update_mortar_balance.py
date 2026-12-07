"""Update only mortar damage fields; keep economy, waves and other towers intact."""
from pathlib import Path
import json
import unreal
root=Path(unreal.Paths.project_dir()).resolve();lib=unreal.EditorAssetLibrary
balance=lib.load_asset('/Game/Pigsty/Data/DA_Balance');records=list(balance.defenses)
spec=next(s for s in records if s.kind==unreal.DefenseKind.PUMPKIN_MORTAR)
fresh=next(s for s in unreal.get_default_object(unreal.PigstyBalance).defenses if s.kind==spec.kind)
before=[spec.damage]+[spec.get_editor_property(p).damage for p in ('tier_two','branch_a','branch_b','tier_four_a')]
spec.damage=fresh.damage
for prop in ('tier_two','branch_a','branch_b','tier_four_a'):
    stats=spec.get_editor_property(prop);stats.damage=fresh.get_editor_property(prop).damage
    if prop=='tier_four_a':stats.nuclear_damage=fresh.tier_four_a.nuclear_damage
    spec.set_editor_property(prop,stats)
balance.defenses=records;lib.save_loaded_asset(balance,False)
after=[spec.damage]+[spec.get_editor_property(p).damage for p in ('tier_two','branch_a','branch_b','tier_four_a')]
(root/'Saved/Validation/mortar_boost.json').write_text(json.dumps({'before':before,'after':after,'order':['level1','level2','heavy3','scatter3','heavy4'],'nuclear_damage':spec.tier_four_a.nuclear_damage,'only_mortar_damage_updated':True},indent=2)+'\n')
unreal.log('PIGSTY_MORTAR_BOOST_READY')
