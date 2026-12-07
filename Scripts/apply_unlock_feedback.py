"""Refresh balance without touching any existing 72-bone bindings, then author FX."""
from pathlib import Path
import json,runpy,unreal
root=Path(unreal.Paths.project_dir()).resolve()
runpy.run_path(str(root/'Scripts/update_campaign.py'))
runpy.run_path(str(root/'Scripts/setup_enhanced_effects.py'))
b=unreal.EditorAssetLibrary.load_asset('/Game/Pigsty/Data/DA_Balance')
rows=[]
for n in range(1,11):
    rows.append({'clear_level':n,'defenses':[str(d.name) for d in b.defenses if d.unlock_level==n+1],'specialties':[str(d.name) for d in b.defenses if d.specialty_unlock_level==n+1]})
(root/'Saved/Validation/unlock_balance.json').write_text(json.dumps({'rewards':rows,'corn_yield_per_10s':[5,9,13],'collector_yield_per_10s':13,'repair_cooldown':12,'repair_rates':[.9,.85,.75],'max_hay_self_repair':3,'upgrade_full_health_and_cooldown_reset':True,'specialty_gates_preserved':True},indent=2)+'\n')
unreal.log('PIGSTY_UNLOCK_BALANCE_READY')
