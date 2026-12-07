"""Apply the requested Royal Queen poison and queen attack intervals."""
from pathlib import Path
import json
import shutil
import unreal

root = Path(unreal.Paths.project_dir()).resolve()
source = root / 'Content/Pigsty/Data/DA_Balance.uasset'
backup = root / 'Saved/Backups/pre_queen_poison_balance/DA_Balance.uasset'
backup.parent.mkdir(parents=True, exist_ok=True)
if not backup.exists():
    shutil.copy2(source, backup)
balance = unreal.EditorAssetLibrary.load_asset('/Game/Pigsty/Data/DA_Balance')
defaults = unreal.get_default_object(unreal.PigstyBalance)
records = list(balance.defenses)
queen = next(s for s in records if s.kind == unreal.DefenseKind.BEEHIVE)
fresh = next(s for s in defaults.defenses if s.kind == queen.kind)
stats = queen.tier_four
before = stats.sting_dps
stats.sting_dps = fresh.tier_four.sting_dps
before_interval = stats.interval
stats.interval = 2.2
assert abs(stats.sting_dps - 10.78) < .001
queen.tier_four = stats
queen_three = queen.branch_b
before_three_interval = queen_three.interval
before_three_dps = queen_three.sting_dps
queen_three.interval = 3.0
queen_three.sting_dps = fresh.branch_b.sting_dps
queen.branch_b = queen_three
balance.defenses = records
unreal.EditorAssetLibrary.save_loaded_asset(balance, False)
report = {'baseline_poison_dps': 22, 'previous_stored_poison_dps': before, 'after_poison_dps': stats.sting_dps,
          'before_attack_intervals': [before_three_interval, before_interval],
          'after_attack_intervals': [queen_three.interval, stats.interval],
          'before_queen_three_dps':before_three_dps,'after_queen_three_dps':queen_three.sting_dps,
          'instant_poison_ticks': {'worker': 1, 'queen_first': 2, 'queen_later': 1},
          'poison_duration_seconds':{'first':4,'later':2},
          'extra_hits_before_modifiers': [217.8,72.6,54.45,29.04],
          'additional_poison_reduction': .3, 'previous_extra_hit_reduction': .45,
          'secondary_target_reduction':.5,'final_attack_intervals_seconds':[3,2.2],
          'reductions_independent': True, 'changed_asset_fields': ['Beehive.TierFour.StingDPS', 'Beehive.BranchB.StingDPS', 'Beehive.BranchB.Interval', 'Beehive.TierFour.Interval']}
output = root / 'Saved/Validation/queen_balance.json'
output.parent.mkdir(parents=True, exist_ok=True)
output.write_text(json.dumps(report, indent=2) + '\n')
unreal.log('PIGSTY_ROYAL_QUEEN_BALANCE_READY')
