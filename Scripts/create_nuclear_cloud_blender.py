"""One inexpensive, vertex-coloured cartoon mushroom cloud; no new Meshy model."""
from pathlib import Path
import json
import bpy
import math
from mathutils import Vector

root=Path(__file__).resolve().parents[1]
out=root/'SourceArt/Derived/17_nuclear_pumpkin';out.mkdir(parents=True,exist_ok=True)
bpy.ops.object.select_all(action='SELECT');bpy.ops.object.delete(use_global=False)
bpy.ops.mesh.primitive_cone_add(vertices=12,radius1=.40,radius2=.72,depth=3.8,location=(0,0,1.9))
stem=bpy.context.object
bpy.ops.mesh.primitive_uv_sphere_add(segments=16,ring_count=8,radius=1,location=(0,0,4.0))
cap=bpy.context.object;cap.scale=(1.65,1.65,.92)
for i in range(6):
    angle=i*math.pi/3
    bpy.ops.mesh.primitive_uv_sphere_add(segments=12,ring_count=6,radius=1,location=(math.cos(angle)*1.03,math.sin(angle)*1.03,4.1))
    bpy.context.object.scale=(.90,.90,.80)
for z,scale in [(1.4,(.57,.57,1.15)),(2.9,(.90,.90,.62))]:
    bpy.ops.mesh.primitive_uv_sphere_add(segments=12,ring_count=6,radius=1,location=(0,0,z))
    bpy.context.object.scale=scale
bpy.ops.object.select_all(action='SELECT');bpy.context.view_layer.objects.active=cap;bpy.ops.object.join();obj=bpy.context.object;obj.name='NuclearMushroom_Low'
bpy.ops.object.transform_apply(location=True,rotation=True,scale=True)
union=obj.modifiers.new('Single smoke surface','REMESH');union.mode='VOXEL';union.voxel_size=.14;union.use_smooth_shade=False;bpy.ops.object.modifier_apply(modifier=union.name)
obj.data.calc_loop_triangles();simplify=obj.modifiers.new('Low poly budget','DECIMATE');simplify.ratio=min(1,680/max(1,len(obj.data.loop_triangles)));bpy.ops.object.modifier_apply(modifier=simplify.name)
for face in obj.data.polygons:face.use_smooth=False
col=obj.data.color_attributes.new(name='Color',type='FLOAT_COLOR',domain='CORNER')
for face in obj.data.polygons:
    for i in face.loop_indices:
        z=obj.data.vertices[obj.data.loops[i].vertex_index].co.z
        brightness=.60+.32*max(0,face.normal.z)+.08*min(1,z/5)
        hot=max(0,1-z/3.5)
        col.data[i].color=((.43+.48*hot)*brightness,(.36+.06*hot)*brightness,(.27-.22*hot)*brightness,1)
bpy.ops.export_scene.fbx(filepath=str(out/'NuclearMushroom_Low.fbx'),use_selection=True,object_types={'MESH'},add_leaf_bones=False,bake_anim=False,axis_forward='-Z',axis_up='Y',apply_unit_scale=True,mesh_smooth_type='FACE')
obj.data.calc_loop_triangles();triangles=len(obj.data.loop_triangles)
(root/'Saved/Validation/nuclear_cloud_geometry.json').write_text(json.dumps({'triangles':triangles,'components_per_explosion':1,'textures':0,'new_lights':0,'generated_by':'Scripts/create_nuclear_cloud_blender.py'},indent=2)+'\n')
print('PIGSTY_NUCLEAR_CLOUD_TRIANGLES',triangles)
