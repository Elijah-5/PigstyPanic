"""Refresh the approved early balance and all corrected animation clips."""
from pathlib import Path
import runpy,unreal
root=Path(unreal.Paths.project_dir()).resolve()
runpy.run_path(str(root/'Scripts/update_campaign.py'))
runpy.run_path(str(root/'Scripts/import_mixamo.py'))
unreal.log('PIGSTY_MAINTENANCE_READY: early balance, hay repair and 36 stable-leg clips')
