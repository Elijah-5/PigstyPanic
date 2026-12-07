from pathlib import Path
import os,runpy,unreal
os.environ['PIGSTY_ANIM_CLIPS']='Stand_and_Chat'
runpy.run_path(str(Path(unreal.Paths.project_dir())/'Scripts/import_mixamo.py'))
