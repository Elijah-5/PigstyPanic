"""Author the updated nuclear visuals and bind the requested mortar damage."""
from pathlib import Path
import runpy
for name in ('import_nuclear_cloud.py','import_nuclear_pumpkin.py','update_mortar_balance.py','import_combat_audio.py'):
    runpy.run_path(str(Path(__file__).with_name(name)))
