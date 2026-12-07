"""Apply the corrected two beehive evolutions and existing supplied attachments."""
from pathlib import Path
import runpy
import unreal
root = Path(unreal.Paths.project_dir()).resolve()
for name in ['update_campaign.py', 'import_healing_accessory.py', 'setup_royal_hive_materials.py']:
    runpy.run_path(str(root / 'Scripts' / name), run_name='__main__')
