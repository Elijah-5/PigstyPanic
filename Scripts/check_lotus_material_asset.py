"""Native, read-only geometry/UV and opaque plumbing checks for Lotus material v3."""
import unreal,json,hashlib
from pathlib import Path
root=Path(unreal.Paths.project_dir()).resolve();a=unreal.load_asset('/Game/Pigsty/Accessories/LotusHealing/LotusHealing_Low');b=unreal.load_asset('/Game/Pigsty/Accessories/LotusHealing/LotusHealing_Sectioned')
def geometry_hash(mesh):
 d=mesh.get_static_mesh_description(0);polys=[]
 for i in range(d.get_polygon_count()):
  pid=unreal.PolygonID(i)
  if not d.is_polygon_valid(pid):continue
  row=[]
  for vi in d.get_polygon_vertex_instances(pid):
   v=d.get_vertex_position(d.get_vertex_instance_vertex(vi));uv=d.get_vertex_instance_uv(vi,0)
   row.append(tuple(round(x,5) for x in (v.x,v.y,v.z,uv.x,uv.y)))
  polys.append(sorted(row))
 return hashlib.sha256(json.dumps(sorted(polys),sort_keys=True).encode()).hexdigest()
x,y=geometry_hash(a),geometry_hash(b);assert x==y,(x,y)
assert b.get_num_sections(0)==10
opaque=[];glass=[]
for n in ['M_LotusGlassEmpty','M_LotusGlassFilled','M_LotusPetalDormant','M_LotusPetalCharged']:
 m=unreal.load_asset('/Game/Pigsty/Materials/'+n);assert m
 mode=m.get_editor_property('blend_mode')
 if 'Glass' in n:assert mode==unreal.BlendMode.BLEND_TRANSLUCENT and not m.get_editor_property('two_sided');glass.append(n)
 else:assert mode==unreal.BlendMode.BLEND_OPAQUE;opaque.append(n)
fixed={}
for slot,name in [('Frame','M_LotusWoodClean'),('Pipe','M_LotusPipeClean'),('Fitting','M_LotusBrassClean'),('Mark','M_LotusMarkClean')]:
 index=b.get_material_index(slot);m=b.get_material(index)
 assert index>=0 and m.get_name()==name and m.get_editor_property('blend_mode')==unreal.BlendMode.BLEND_OPAQUE,(slot,m)
 fixed[slot]=name
d=b.get_static_mesh_description(0);minimum=1000
for j,slot in enumerate(b.get_editor_property('static_materials')):
 if str(slot.material_slot_name).startswith('Glass'):
  for pid in d.get_polygon_group_polygons(unreal.PolygonGroupID(j)):
   minimum=min(minimum,min(d.get_vertex_position(d.get_vertex_instance_vertex(vi)).z for vi in d.get_polygon_vertex_instances(pid)))
assert minimum>=17.5,minimum
r={'identical_positions_and_uv0':x==y,'geometry_uv0_hash':x,'source_triangles':a.get_static_mesh_description(0).get_polygon_count(),'derived_triangles':b.get_static_mesh_description(0).get_polygon_count(),'material_sections':10,'true_translucent_glass':glass,'opaque_caps':opaque,'fixed_opaque_materials':fixed,'minimum_glass_vertex_z':minimum}
out=root/'Saved/Validation/lotus-material-v3';out.mkdir(parents=True,exist_ok=True);(out/'asset-check.json').write_text(json.dumps(r,indent=2)+'\n');print('PIGSTY_LOTUS_ASSET_CHECK',json.dumps(r))
