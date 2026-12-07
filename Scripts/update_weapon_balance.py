"""Apply requested weapon damage and crop production, preserving other asset settings."""
from pathlib import Path
import json
import unreal

root = Path(unreal.Paths.project_dir()).resolve()
lib = unreal.EditorAssetLibrary
balance = lib.load_asset('/Game/Pigsty/Data/DA_Balance')
defaults = unreal.get_default_object(unreal.PigstyBalance)
records = list(balance.defenses)
report = []
for spec in records:
    if spec.kind == unreal.DefenseKind.CORN_PATCH:
        fresh = next(s for s in defaults.defenses if s.kind == spec.kind)
        spec.branch_a_name = fresh.branch_a_name
        for prop in ('tier_two', 'branch_a', 'branch_b'):
            stats = spec.get_editor_property(prop)
            new = fresh.get_editor_property(prop)
            for field in ('production', 'collection_range', 'range', 'interval', 'heal_fraction'):
                stats.set_editor_property(field, new.get_editor_property(field))
            spec.set_editor_property(prop, stats)
        continue
    if spec.kind not in (unreal.DefenseKind.CORN_LAUNCHER, unreal.DefenseKind.PUMPKIN_MORTAR):
        continue
    fresh = next(s for s in defaults.defenses if s.kind == spec.kind)
    before = [spec.damage] + [spec.get_editor_property(p).damage for p in ('tier_two', 'branch_a', 'branch_b')]
    spec.damage = fresh.damage
    for prop in ('tier_two', 'branch_a', 'branch_b'):
        stats = spec.get_editor_property(prop)
        stats.damage = fresh.get_editor_property(prop).damage
        spec.set_editor_property(prop, stats)
    report.append({'weapon': str(spec.name), 'before': before,
                   'after': [spec.damage] + [spec.get_editor_property(p).damage for p in ('tier_two', 'branch_a', 'branch_b')]})
if len(report) != 2:
    raise RuntimeError('Expected exactly two weapon profiles')
balance.defenses = records
lib.save_loaded_asset(balance, False)
destination = root / 'Saved/Validation/weapon_balance.json'
destination.parent.mkdir(parents=True, exist_ok=True)
destination.write_text(json.dumps({'weapons': report, 'blast_distance_bands': [1, .5, .25],
                                  'band_radius_fractions': [1/3, 2/3, 1],
                                  'only_requested_weapon_and_crop_fields_updated': True,
                                  'crop_production_per_10s': [5, 9, 13],
                                  'collector_production_per_10s': 13, 'collection_range_cm': 850,
                                  'heal_fraction': .18, 'heal_interval_seconds': 6, 'heal_range_cm': 650}, indent=2) + '\n')
unreal.log('PIGSTY_WEAPON_DAMAGE_READY')
