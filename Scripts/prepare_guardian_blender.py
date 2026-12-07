"""Reduce the user-supplied guardian and render a square, transparent UI portrait."""
from pathlib import Path
import bpy, json
from mathutils import Vector
root=Path(__file__).resolve().parents[1]
source=root/'SourceArt/Incoming/19_tin_scarecrow';out=root/'SourceArt/Derived/19_tin_scarecrow';out.mkdir(parents=True,exist_ok=True)
bpy.context.preferences.filepaths.save_version=0
bpy.ops.object.select_all(action='SELECT');bpy.ops.object.delete(use_global=False)
bpy.ops.import_scene.fbx(filepath=str(next(source.glob('*.fbx'))))
meshes=[o for o in bpy.context.scene.objects if o.type=='MESH']
bpy.ops.object.select_all(action='DESELECT')
for o in meshes:o.select_set(True)
bpy.context.view_layer.objects.active=meshes[0]
if len(meshes)>1:bpy.ops.object.join()
obj=bpy.context.object;obj.name='TinScarecrow_Low';bpy.ops.object.transform_apply(location=True,rotation=True,scale=True)
obj.data.calc_loop_triangles();original=len(obj.data.loop_triangles)
if original>2800:
 m=obj.modifiers.new('Low-poly silhouette','DECIMATE');m.ratio=2800/original;m.use_collapse_triangulate=True;bpy.ops.object.modifier_apply(modifier=m.name)
assert obj.data.uv_layers,'Source model must retain UV coordinates'
lo=Vector(tuple(min(v.co[k] for v in obj.data.vertices) for k in range(3)));hi=Vector(tuple(max(v.co[k] for v in obj.data.vertices) for k in range(3)))
center=Vector(((lo.x+hi.x)/2,(lo.y+hi.y)/2,lo.z));scale=2/max(hi-lo)
for v in obj.data.vertices:v.co=(v.co-center)*scale
obj.data.calc_loop_triangles();triangles=len(obj.data.loop_triangles)
mat=bpy.data.materials.new('Guardian_preview');mat.use_nodes=True;n=mat.node_tree.nodes;p=n.get('Principled BSDF');p.inputs['Roughness'].default_value=.8
t=n.new('ShaderNodeTexImage');t.image=bpy.data.images.load(str(next(source.glob('*_texture.png'))));mat.node_tree.links.new(t.outputs['Color'],p.inputs['Base Color']);obj.data.materials.clear();obj.data.materials.append(mat)
bpy.ops.export_scene.fbx(filepath=str(out/'TinScarecrow_Low.fbx'),use_selection=True,object_types={'MESH'},add_leaf_bones=False,bake_anim=False,axis_forward='-Z',axis_up='Y',apply_unit_scale=True)
scene=bpy.context.scene;scene.render.engine='CYCLES';scene.cycles.samples=24;scene.render.resolution_x=512;scene.render.resolution_y=512;scene.render.resolution_percentage=100;scene.render.film_transparent=True
scene.world.color=(.7,.7,.7)
for pos,power in [((0,-4,6),450),((4,1,4),350),((-4,2,4),250)]:
 bpy.ops.object.light_add(type='AREA',location=pos);light=bpy.context.object;light.data.energy=power;light.data.shape='DISK';light.data.size=5;light.rotation_euler=(Vector((0,0,1))-light.location).to_track_quat('-Z','Y').to_euler()
bpy.ops.object.camera_add(location=(3,-6,3.0));camera=bpy.context.object;camera.rotation_euler=(Vector((0,0,1))-camera.location).to_track_quat('-Z','Y').to_euler();camera.data.type='ORTHO';camera.data.ortho_scale=2.8;scene.camera=camera
scene.render.image_settings.file_format='PNG';scene.render.filepath=str(out/'Scarecrow.png');bpy.ops.render.render(write_still=True)
bpy.ops.wm.save_as_mainfile(filepath=str(out/'TinScarecrow_Low.blend'))
(root/'Saved/Validation/guardian_geometry.json').write_text(json.dumps({'source_triangles':original,'runtime_triangles':triangles,'uv_retained':True,'icon_size':[512,512],'source_unchanged':True},indent=2))
