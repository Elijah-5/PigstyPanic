"""One editor invocation: migrate campaign data, import supplied new humanoids, then UI."""
from pathlib import Path
import os,runpy,unreal
root=Path(unreal.Paths.project_dir()).resolve()
runpy.run_path(str(root/'Scripts/update_campaign.py'))
os.environ['PIGSTY_IMPORT_SLOTS']='10_priest,11_slinger'
runpy.run_path(str(root/'Scripts/import_meshy.py'))
runpy.run_path(str(root/'Scripts/import_ui.py'))
unreal.log('PIGSTY_SETUP_COMPLETE')
