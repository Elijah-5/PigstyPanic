"""Author a tiny original faceted purple stinger; no extra Meshy model required."""
from pathlib import Path
import json
import math
import bpy

root = Path(__file__).resolve().parents[1]
out = root / 'SourceArt/Derived/BeeQueen'
out.mkdir(parents=True, exist_ok=True)
bpy.context.preferences.filepaths.save_version = 0
bpy.ops.object.select_all(action='SELECT')
bpy.ops.object.delete(use_global=False)
vertices = [(0, 0, 0)]
for z, radius in [(0, .065), (.08, .095)]:
    vertices.extend((radius*math.cos(i*math.tau/8), radius*math.sin(i*math.tau/8), z) for i in range(8))
vertices.append((0, 0, .38))
faces = []
for i in range(8):
    n = (i+1) % 8
    faces.extend([(0, 1+n, 1+i), (1+i, 1+n, 9+n), (1+i, 9+n, 9+i), (9+i, 9+n, 17)])
mesh = bpy.data.meshes.new('QueenStinger')
mesh.from_pydata(vertices, [], faces)
mesh.update()
uv = mesh.uv_layers.new(name='HeightGradient')
for face in mesh.polygons:
    face.use_smooth = False
    for loop in face.loop_indices:
        co = mesh.vertices[mesh.loops[loop].vertex_index].co
        uv.data[loop].uv = (.5+math.atan2(co.y, co.x)/math.tau, co.z/.38)
obj = bpy.data.objects.new('QueenStinger', mesh)
bpy.context.collection.objects.link(obj)
bpy.context.view_layer.objects.active = obj
obj.select_set(True)
material = bpy.data.materials.new('QueenStingerPurple')
material.diffuse_color = (.40, .035, .78, 1)
mesh.materials.append(material)
bpy.ops.export_scene.fbx(filepath=str(out / 'QueenStinger.fbx'), use_selection=True, object_types={'MESH'}, axis_forward='-Z', axis_up='Y', add_leaf_bones=False, bake_anim=False, mesh_smooth_type='FACE')
bpy.ops.wm.save_as_mainfile(filepath=str(out / 'QueenStinger.blend'))
(root / 'Saved/Validation/queen_stinger_geometry.json').write_text(json.dumps({'triangles': len(faces), 'vertices': len(vertices), 'length_cm': 38, 'maximum_radius_cm': 9.5, 'materials': 1, 'origin': 'Original procedural geometry', 'additional_meshy_budget': 0, 'uv': 'Height gradient, preserves flat facets'}, indent=2) + '\n')
print('PIGSTY_QUEEN_STINGER_READY', len(faces), 'triangles')
