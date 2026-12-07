"""Derive a ~1,600 triangle crown; retain the original export and UV texture."""
from pathlib import Path
import json
import math
import bpy
from mathutils import Vector

root = Path(__file__).resolve().parents[1]
source = root / 'SourceArt/Incoming/16_mud_healing'
out = root / 'SourceArt/Derived/16_mud_healing'
out.mkdir(parents=True, exist_ok=True)
bpy.context.preferences.filepaths.save_version = 0
bpy.ops.object.select_all(action='SELECT')
bpy.ops.object.delete(use_global=False)
fbx = next(source.glob('*.fbx'))
bpy.ops.import_scene.fbx(filepath=str(fbx))
meshes = [o for o in bpy.context.scene.objects if o.type == 'MESH']
for o in bpy.context.selected_objects: o.select_set(False)
for o in meshes: o.select_set(True)
bpy.context.view_layer.objects.active = meshes[0]
if len(meshes) > 1: bpy.ops.object.join()
obj = bpy.context.object
obj.name = 'LotusHealing_Low'
bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
def bounds():
    return [Vector(tuple(min(v.co[k] for v in obj.data.vertices) for k in range(3))), Vector(tuple(max(v.co[k] for v in obj.data.vertices) for k in range(3)))]
def tris():
    obj.data.calc_loop_triangles()
    return len(obj.data.loop_triangles)
original = tris()
old_bounds = bounds()
if not obj.data.uv_layers: raise RuntimeError('Crown is missing original UVs')
target = 1800
decimate = obj.modifiers.new('Economical silhouette', 'DECIMATE')
decimate.decimate_type = 'COLLAPSE'
decimate.ratio = min(1, target / original)
decimate.use_collapse_triangulate = True
bpy.ops.object.modifier_apply(modifier=decimate.name)
new_bounds = bounds()
result = tris()
if result > 2000: raise RuntimeError('Crown remains above the triangle budget')
if not obj.data.uv_layers or len(obj.data.uv_layers.active.data) == 0: raise RuntimeError('UV layer was lost')
size_error = max(abs((new_bounds[1][k]-new_bounds[0][k])/(old_bounds[1][k]-old_bounds[0][k])-1) for k in range(3) if old_bounds[1][k]-old_bounds[0][k] > .001)
if size_error > .08: raise RuntimeError('Crown silhouette shrank excessively')
# Keep the source origin and orientation; scale and placement are authored in UE.
bpy.ops.object.select_all(action='DESELECT')
obj.select_set(True)
bpy.context.view_layer.objects.active = obj
destination = out / 'LotusHealing_Low.fbx'
bpy.ops.export_scene.fbx(filepath=str(destination), use_selection=True, object_types={'MESH'}, add_leaf_bones=False, bake_anim=False, axis_forward='-Z', axis_up='Y', apply_unit_scale=True)
bpy.ops.wm.save_as_mainfile(filepath=str(out / 'LotusHealing_Low.blend'))
report = {'source': str(fbx.relative_to(root)), 'derived': str(destination.relative_to(root)), 'original_triangles': original, 'runtime_triangles': result, 'reduction_percent': round(100*(1-result/original),2), 'bounds_before': [list(v) for v in old_bounds], 'bounds_after': [list(v) for v in new_bounds], 'maximum_size_change': size_error, 'original_uv_layer_retained': True, 'original_source_retained': True}
(root / 'Saved/Validation/healing_accessory_reduction.json').write_text(json.dumps(report, indent=2) + '\n')
print('PIGSTY_HEALING_ACCESSORY_REDUCED', json.dumps(report))
