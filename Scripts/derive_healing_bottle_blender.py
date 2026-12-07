"""Reuse one lotus cap from the supplied attachment on an economical round bottle."""
from pathlib import Path
import json
import bpy
import bmesh
from mathutils import Vector

root = Path(__file__).resolve().parents[1]
out = root / 'SourceArt/Derived/16_mud_healing'
bpy.context.preferences.filepaths.save_version = 0
bpy.ops.object.select_all(action='SELECT')
bpy.ops.object.delete(use_global=False)
bpy.ops.import_scene.fbx(filepath=str(out / 'LotusHealing_Low.fbx'))
obj = next(o for o in bpy.context.scene.objects if o.type == 'MESH')
bpy.context.view_layer.objects.active = obj
bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
tip = max(obj.data.vertices, key=lambda v: v.co.z).co.copy()
keep = set()
for f in obj.data.polygons:
    center = sum((obj.data.vertices[i].co for i in f.vertices), Vector()) / len(f.vertices)
    if center.z > tip.z-.30 and (Vector((center.x, center.y, 0))-Vector((tip.x, tip.y, 0))).length < .29:
        keep.add(f.index)
if len(keep) < 12: raise RuntimeError('Cannot isolate a lotus cap')
bm = bmesh.new()
bm.from_mesh(obj.data)
bm.faces.ensure_lookup_table()
bmesh.ops.delete(bm, geom=[f for f in bm.faces if f.index not in keep], context='FACES')
bmesh.ops.delete(bm, geom=[v for v in bm.verts if not v.link_faces], context='VERTS')
boundary = [e for e in bm.edges if e.is_boundary]
if boundary: bmesh.ops.holes_fill(bm, edges=boundary, sides=0)
bm.to_mesh(obj.data)
bm.free()
lo = Vector(tuple(min(v.co[k] for v in obj.data.vertices) for k in range(3)))
hi = Vector(tuple(max(v.co[k] for v in obj.data.vertices) for k in range(3)))
for v in obj.data.vertices: v.co -= Vector(((lo.x+hi.x)/2, (lo.y+hi.y)/2, lo.z-.23))
obj.name = 'OriginalLotusCap'
cap_count = sum(len(f.vertices)-2 for f in obj.data.polygons)
bottle_material = bpy.data.materials.new('BottleMint')
bottle_material.diffuse_color = (.23, .78, .56, 1)
bpy.ops.mesh.primitive_ico_sphere_add(subdivisions=2, radius=1, location=(0, 0, .02))
body = bpy.context.object
body.name = 'SimpleBottleBody'
body.scale = (.18, .18, .23)
body.data.materials.clear()
body.data.materials.append(bottle_material)
bpy.ops.mesh.primitive_cylinder_add(vertices=8, radius=.075, depth=.10, location=(0, 0, .25))
neck = bpy.context.object
neck.data.materials.clear()
neck.data.materials.append(bottle_material)
bpy.ops.object.select_all(action='DESELECT')
for o in (obj, body, neck): o.select_set(True)
bpy.context.view_layer.objects.active = obj
bpy.ops.object.join()
bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
obj.name = 'LotusHealingBottle'
obj.data.calc_loop_triangles()
count = len(obj.data.loop_triangles)
if count > 700: raise RuntimeError('Bottle exceeds its small projectile budget')
bpy.ops.export_scene.fbx(filepath=str(out / 'HealingBottle.fbx'), use_selection=True, object_types={'MESH'}, axis_forward='-Z', axis_up='Y', add_leaf_bones=False, bake_anim=False)
bpy.ops.wm.save_as_mainfile(filepath=str(out / 'HealingBottle.blend'))
(root / 'Saved/Validation/healing_bottle_derived.json').write_text(json.dumps({'file': 'SourceArt/Derived/16_mud_healing/HealingBottle.fbx', 'triangles': count, 'original_cap_triangles': cap_count, 'reused_source': '16_mud_healing', 'additional_model_budget': 0, 'body': 'Simple faceted round bottle; eight-sided neck', 'cap_uv_retained': True}, indent=2) + '\n')
print('PIGSTY_HEALING_BOTTLE', count, 'triangles, cap', cap_count)
