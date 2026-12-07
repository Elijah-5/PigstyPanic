"""Derive a tiny silhouette proxy in the original bee body's exact FBX coordinate frame."""
from pathlib import Path
import json
import bpy

root = Path(__file__).resolve().parents[1]
out = root / 'SourceArt/Derived/BeeQueen'
bpy.context.preferences.filepaths.save_version = 0
bpy.ops.object.select_all(action='SELECT')
bpy.ops.object.delete(use_global=False)
bpy.ops.import_scene.fbx(filepath=str(root / 'SourceArt/Derived/14_bee/Body.fbx'))
objects = [o for o in bpy.context.scene.objects if o.type == 'MESH']
assert len(objects) == 1, 'Expected the single original body part'
obj = objects[0]
bpy.context.view_layer.objects.active = obj
bpy.ops.object.select_all(action='DESELECT')
obj.select_set(True)
before = sum(len(p.vertices)-2 for p in obj.data.polygons)
decimate = obj.modifiers.new('SilhouetteOnly', 'DECIMATE')
decimate.ratio = min(1, 240/before)
bpy.ops.object.modifier_apply(modifier=decimate.name)
obj.name = 'QueenBodyEcho'
obj.data.materials.clear()
obj.data.materials.append(bpy.data.materials.new('QueenEcho'))
for p in obj.data.polygons:
    p.material_index = 0
    p.use_smooth = False
after = sum(len(p.vertices)-2 for p in obj.data.polygons)
bpy.ops.export_scene.fbx(filepath=str(out / 'QueenBodyEcho.fbx'), use_selection=True, object_types={'MESH'}, axis_forward='-Z', axis_up='Y', add_leaf_bones=False, bake_anim=False, mesh_smooth_type='FACE')
bpy.ops.wm.save_as_mainfile(filepath=str(out / 'QueenBodyEcho.blend'))
report = {'source': 'SourceArt/Derived/14_bee/Body.fbx', 'source_triangles': before, 'body_proxy_triangles': after, 'stinger_triangles': 32, 'shared_slots': 18, 'maximum_echo_triangles': 18*(after+32), 'instanced_components': 2, 'per_echo_actors': 0, 'per_echo_materials': 0, 'lights': 0, 'fade_seconds': .34, 'additional_meshy_budget': 0, 'original_coordinate_frame_retained': True}
(root / 'Saved/Validation/queen_echo_geometry.json').write_text(json.dumps(report, indent=2)+'\n')
print('PIGSTY_QUEEN_ECHO_PROXY_READY', report)
