"""Inspect the supplied saboteur UVs and locate the baked chest discoloration."""
from pathlib import Path
import json
import bpy
from mathutils import Vector

root = Path(__file__).resolve().parents[1]
source = root / 'SourceArt/Incoming/18_saboteur'
bpy.ops.object.select_all(action='SELECT')
bpy.ops.object.delete(use_global=False)
bpy.ops.import_scene.fbx(filepath=str(next(source.glob('*.fbx'))))
mesh = next(o for o in bpy.context.scene.objects if o.type == 'MESH')
bpy.context.view_layer.objects.active = mesh
bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
mesh.data.calc_loop_triangles()
uv = mesh.data.uv_layers.active.data
verts = mesh.data.vertices
lo = [min(v.co[k] for v in verts) for k in range(3)]
hi = [max(v.co[k] for v in verts) for k in range(3)]
regions = {'patch': (970, 490, 1075, 575), 'face': (1405, 1535, 1590, 1740)}
located = {}
for name, (x0, y0, x1, y1) in regions.items():
    faces = []
    for tri in mesh.data.loop_triangles:
        t = sum((uv[i].uv for i in tri.loops), Vector((0, 0))) / 3
        px, py = t.x * 2048, (1 - t.y) * 2048
        if x0 <= px <= x1 and y0 <= py <= y1:
            p = sum((verts[i].co for i in tri.vertices), Vector()) / 3
            faces.append({'uv_pixel': [px, py], 'position': list(p), 'normal': list(tri.normal), 'area': tri.area})
    located[name] = faces
report = {'bounds': [lo, hi], 'triangles': len(mesh.data.loop_triangles), 'vertices': len(verts), 'uv_loops': len(uv), 'regions': located}
out = root / 'Saved/Validation/saboteur_texture'
out.mkdir(parents=True, exist_ok=True)
(out / 'uv_probe.json').write_text(json.dumps(report, indent=2) + '\n')
print('SABOTEUR_PROBE', json.dumps({'bounds': report['bounds'], 'triangles': report['triangles'], 'region_faces': {k: len(v) for k, v in located.items()}}))
