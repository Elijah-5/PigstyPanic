"""Read native enemy health for the offline fixed-horizon scoring denominator."""
from pathlib import Path
import unreal,json
r=Path(unreal.Paths.project_dir()).resolve();b=unreal.EditorAssetLibrary.load_asset('/Game/Pigsty/Data/DA_Balance');rows=[]
for i,e in enumerate(b.get_editor_property('invaders')):
 rows.append({'index':i,'kind':str(e.get_editor_property('kind')),'health':e.get_editor_property('max_health')})
assert len(rows)==7
(r/'Config/Balance/audit-enemies.json').write_text(json.dumps({'enemies':rows,'source':'DA_Balance native read-only export','tier_multipliers':{'1':1,'2':1.3,'3':2,'4':6},'elite_kinds':[0,2,4,6]},indent=2)+'\n');unreal.log('PIGSTY_AUDIT_ENEMIES '+str(rows))
