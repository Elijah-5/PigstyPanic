from pathlib import Path
import runpy,unreal
r=Path(unreal.Paths.project_dir())
runpy.run_path(str(r/'Scripts/update_campaign.py'))
runpy.run_path(str(r/'Scripts/fix_effect_materials.py'))
