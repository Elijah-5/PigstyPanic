"""Install just the two optional low-poly attachments, serially preserving balance."""
from pathlib import Path
import runpy
import unreal
root = Path(unreal.Paths.project_dir()).resolve()
for script in ('import_bee_crown.py', 'import_healing_accessory.py'):
    runpy.run_path(str(root / 'Scripts' / script), run_name='__main__')
