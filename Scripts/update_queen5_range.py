"""Narrow Queen V targeting without replacing any mesh, material or other stats."""
from pathlib import Path
import json
import unreal

root = Path(unreal.Paths.project_dir()).resolve()
balance = unreal.EditorAssetLibrary.load_asset('/Game/Pigsty/Data/DA_Balance')
defenses = list(balance.defenses)
hive = next(item for item in defenses if item.kind == unreal.DefenseKind.BEEHIVE)
stats = hive.tier_five
fields = ['interval', 'sting_dps', 'targets', 'health', 'heal_cut', 'vulnerability']
before = {name: getattr(stats, name) for name in fields}
old_range = stats.range
stats.range = 1600.0
hive.tier_five = stats
balance.defenses = defenses
assert unreal.EditorAssetLibrary.save_loaded_asset(balance, False)
after = next(item for item in balance.defenses if item.kind == unreal.DefenseKind.BEEHIVE).tier_five
assert after.range == 1600.0
assert before == {name: getattr(after, name) for name in fields}
report = {'old_targeting_cm': old_range, 'targeting_cm': after.range,
          'finisher_radius_cm': 180, 'other_tier_five_stats_unchanged': True,
          'preserved_stats': before, 'model_and_material_bindings_replaced': False}
out = root / 'Saved/Validation/queen5_range_update.json'
out.write_text(json.dumps(report, indent=2) + '\n')
unreal.log('PIGSTY_QUEEN5_RANGE_UPDATED')
