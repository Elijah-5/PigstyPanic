"""Place the healing rack outside the feet and use explicit UE rotation axes."""
from pathlib import Path
import runpy
import unreal
root = Path(unreal.Paths.project_dir()).resolve()
for name in ['import_bee_crown.py', 'import_healing_accessory.py']:
    runpy.run_path(str(root / 'Scripts' / name), run_name='__main__')
balance = unreal.EditorAssetLibrary.load_asset('/Game/Pigsty/Data/DA_Balance')
unreal.log('PIGSTY_CROWN_ROTATION: ' + str(balance.queen_accessory_rotation))
