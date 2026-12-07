from pathlib import Path
import unreal,json
root=Path(unreal.Paths.project_dir()).resolve();b=unreal.load_asset('/Game/Pigsty/Data/DA_Balance');rows=[]
for s in b.defenses:
 if s.kind not in [unreal.DefenseKind.CORN_LAUNCHER,unreal.DefenseKind.PUMPKIN_MORTAR,unreal.DefenseKind.HAY_BARRICADE,unreal.DefenseKind.BEEHIVE]:continue
 row={'kind':str(s.kind),'offset':str(s.mesh_offset),'scale':str(s.mesh_scale),'rotation':str(s.mesh_rotation),'pivot':str(s.turret_pivot)}
 for key in ['mesh','base_mesh']:
  m=unreal.load_asset(str(getattr(s,key))) if getattr(s,key) else None
  if m:
   row[key]={'asset':m.get_path_name(),'materials':[str(x.material_interface.get_path_name()) if x.material_interface else None for x in m.static_materials],'bounds':str(m.get_bounds())}
 rows.append(row)
out=root/'Saved/Validation/tier5-evolution';out.mkdir(parents=True,exist_ok=True);(out/'sources.json').write_text(json.dumps(rows,indent=2)+'\n');print(json.dumps(rows))
