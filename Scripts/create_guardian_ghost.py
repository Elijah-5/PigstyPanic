"""Original low-poly pan-lid proxy for the pooled ghost shield effect."""
from pathlib import Path
import bpy,math,json
root=Path(__file__).resolve().parents[1];out=root/'SourceArt/Derived/19_tin_scarecrow';out.mkdir(parents=True,exist_ok=True)
bpy.ops.object.select_all(action='SELECT');bpy.ops.object.delete(use_global=False)
rings=[(.5,-.025,1),(.5,.012,1),(.425,.03,.85),(.36,.045,.22),(.11,.055,.3),(.09,.12,.95)]
verts=[];colors=[];faces=[];N=12
for radius,z,glow in rings:
 for i in range(N):
  a=i*math.tau/N;verts.append((math.cos(a)*radius,math.sin(a)*radius,z));colors.append(glow)
for ring in range(len(rings)-1):
 for i in range(N):faces.append((ring*N+i,ring*N+(i+1)%N,(ring+1)*N+(i+1)%N,(ring+1)*N+i))
faces.append(tuple((len(rings)-1)*N+i for i in range(N)))
m=bpy.data.meshes.new('GhostPanLid');m.from_pydata(verts,[],faces);m.update();o=bpy.data.objects.new('GhostPanLid',m);bpy.context.collection.objects.link(o);bpy.context.view_layer.objects.active=o;o.select_set(True)
c=m.color_attributes.new(name='Glow',type='FLOAT_COLOR',domain='CORNER')
for p in m.polygons:
 for i in p.loop_indices:
  g=colors[m.loops[i].vertex_index];c.data[i].color=(g,g,g,1)
m.calc_loop_triangles();tri=len(m.loop_triangles)
bpy.ops.export_scene.fbx(filepath=str(out/'GhostPanLid.fbx'),use_selection=True,object_types={'MESH'},add_leaf_bones=False,bake_anim=False,axis_forward='-Z',axis_up='Y',apply_unit_scale=True)
bpy.ops.wm.save_as_mainfile(filepath=str(out/'GhostPanLid.blend'))
(root/'Saved/Validation/guardian_ghost_geometry.json').write_text(json.dumps({'triangles':tri,'vertices':len(verts),'original_procedural_mesh':True,'new_meshy_models':0},indent=2))
