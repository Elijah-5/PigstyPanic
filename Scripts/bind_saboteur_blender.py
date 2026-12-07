"""Bind only the new saboteur to the user's verified full Meshy hierarchy."""
from pathlib import Path
import json
import bpy
from mathutils import Vector, Matrix
from mathutils.bvhtree import BVHTree
from mathutils.geometry import barycentric_transform

root = Path(__file__).resolve().parents[1]
folder = root/'SourceArt/Derived/18_saboteur'
bpy.context.preferences.filepaths.save_version = 0
def clear():
    for obj in list(bpy.data.objects):
        bpy.data.objects.remove(obj, do_unlink=True)
def bounds(points):
    return Vector([min(p[i] for p in points) for i in range(3)]), Vector([max(p[i] for p in points) for i in range(3)])
def short(name):
    return name.replace('mixamorig:', '')
clear()
source = next((root/'SourceArt/AnimationSource/Walking').glob('*.fbx'))
bpy.ops.import_scene.fbx(filepath=str(source))
src_rig = next(o for o in bpy.data.objects if o.type=='ARMATURE')
src_mesh = next(o for o in bpy.data.objects if o.type=='MESH')
points = [src_mesh.matrix_world@v.co for v in src_mesh.data.vertices]
lo, hi = bounds(points)
normal = Matrix.Scale(2/(hi.z-lo.z), 4) @ Matrix.Translation(Vector((-(lo.x+hi.x)/2, -(lo.y+hi.y)/2, -lo.z)))
src_vertices = [normal@p for p in points]
src_groups = {g.index: short(g.name) for g in src_mesh.vertex_groups}
weights = [[(src_groups[g.group], g.weight) for g in v.groups] for v in src_mesh.data.vertices]
src_mesh.data.calc_loop_triangles()
triangles = [tuple(t.vertices) for t in src_mesh.data.loop_triangles]
bones = [{'name':short(b.name), 'parent':short(b.parent.name) if b.parent else None,
          'head':normal@src_rig.matrix_world@b.head_local,
          'tail':normal@src_rig.matrix_world@b.tail_local,
          'z':(normal@src_rig.matrix_world@b.matrix_local).to_3x3().col[2].normalized()}
         for b in src_rig.data.bones]
src_width = max(v.x for v in src_vertices)-min(v.x for v in src_vertices)
bpy.ops.wm.open_mainfile(filepath=str(folder/'Saboteur_HeatReady.blend'))
mesh = next(o for o in bpy.data.objects if o.type=='MESH')
for obj in list(bpy.data.objects):
    if obj!=mesh:
        bpy.data.objects.remove(obj, do_unlink=True)
mesh.name = 'Body'
lo, hi = bounds([mesh.matrix_world@v.co for v in mesh.data.vertices])
target_normal = Matrix.Scale(2/(hi.z-lo.z), 4) @ Matrix.Translation(Vector((-(lo.x+hi.x)/2, -(lo.y+hi.y)/2, -lo.z)))
for v in mesh.data.vertices:
    v.co = target_normal@mesh.matrix_world@v.co
mesh.matrix_world = Matrix.Identity(4)
uv_before = [tuple(v.uv) for v in mesh.data.uv_layers.active.data]
color_before = [tuple(v.color) for v in mesh.data.color_attributes['GameColor'].data]
lo, hi = bounds([v.co for v in mesh.data.vertices])
fit_x = (hi.x-lo.x)/src_width
arm = bpy.data.armatures.new('MeshyRig72')
rig = bpy.data.objects.new('PigstyMeshyRig', arm)
bpy.context.collection.objects.link(rig)
bpy.ops.object.select_all(action='DESELECT')
rig.select_set(True)
bpy.context.view_layer.objects.active = rig
bpy.ops.object.mode_set(mode='EDIT')
for b in bones:
    edit = arm.edit_bones.new(b['name'])
    edit.head = Vector((b['head'].x*fit_x,b['head'].y,b['head'].z))
    edit.tail = Vector((b['tail'].x*fit_x,b['tail'].y,b['tail'].z))
    edit.align_roll(Vector((b['z'].x*fit_x,b['z'].y,b['z'].z)).normalized())
    if b['parent']:
        edit.parent = arm.edit_bones[b['parent']]
bpy.ops.object.mode_set(mode='OBJECT')
coords = [Vector((v.x*fit_x,v.y,v.z)) for v in src_vertices]
tree = BVHTree.FromPolygons(coords, triangles, all_triangles=True)
mesh.vertex_groups.clear()
for b in bones:
    mesh.vertex_groups.new(name=b['name'])
max_influences = 0
for v in mesh.data.vertices:
    hit, normal, index, distance = tree.find_nearest(v.co)
    ids = triangles[index]
    a,b,c = [coords[i] for i in ids]
    bary = barycentric_transform(hit,a,b,c,Vector((1,0,0)),Vector((0,1,0)),Vector((0,0,1)))
    values = {}
    for i,f in zip(ids,bary):
        for name, weight in weights[i]:
            values[name] = values.get(name,0)+weight*max(0,float(f))
    chosen = [(n,w) for n,w in sorted(values.items(),key=lambda p:-p[1])[:4] if w>1e-7]
    total = sum(w for n,w in chosen)
    if total<=0:
        raise RuntimeError('Unweighted saboteur vertex')
    for name, weight in chosen:
        mesh.vertex_groups[name].add([v.index],weight/total,'REPLACE')
    max_influences = max(max_influences,len(chosen))
mesh.parent = rig
mesh.matrix_parent_inverse = Matrix.Identity(4)
mod = mesh.modifiers.new('MeshySkin','ARMATURE')
mod.object = rig
assert uv_before==[tuple(v.uv) for v in mesh.data.uv_layers.active.data]
assert color_before==[tuple(v.color) for v in mesh.data.color_attributes['GameColor'].data]
assert all(abs(sum(g.weight for g in v.groups)-1)<1e-5 for v in mesh.data.vertices)
bpy.ops.object.select_all(action='DESELECT')
rig.select_set(True)
mesh.select_set(True)
bpy.context.view_layer.objects.active = rig
bpy.ops.export_scene.fbx(filepath=str(folder/'MeshyHumanoid.fbx'),use_selection=True,
    object_types={'MESH','ARMATURE'},axis_forward='-Z',axis_up='Y',add_leaf_bones=False,
    bake_anim=False,use_mesh_modifiers=False)
bpy.ops.wm.save_as_mainfile(filepath=str(folder/'EditableMeshyRig.blend'))
report = {'source':str(source.relative_to(root)), 'mesh':'SourceArt/Derived/18_saboteur/MeshyHumanoid.fbx',
          'bones':len(bones),'vertices':len(mesh.data.vertices),'triangles':len(mesh.data.polygons),
          'max_influences':max_influences,'unweighted_vertices':0,'uv_preserved':True,
          'blush_preserved':True,'lateral_fit':fit_x,'motion_amplitude_gain':1.0,
          'method':'Verified supplied source skin; barycentric transfer, four normalized influences; original full hierarchy.'}
(root/'Saved/Validation/saboteur_rig.json').write_text(json.dumps(report,indent=2)+'\n')
print('SABOTEUR_RIG_READY',json.dumps(report))
