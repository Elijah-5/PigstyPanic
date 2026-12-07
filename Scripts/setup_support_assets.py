"""Import the three user-supplied support meshes and their animated parts."""
from pathlib import Path
import os,runpy,unreal
root=Path(unreal.Paths.project_dir()).resolve()
os.environ['PIGSTY_IMPORT_SLOTS']='12_mud_sprinkler,13_beehive,14_bee'
runpy.run_path(str(root/'Scripts/import_meshy.py'))
runpy.run_path(str(root/'Scripts/import_parts.py'))
unreal.log('PIGSTY_SUPPORT_READY: two towers and independent animated bee')
