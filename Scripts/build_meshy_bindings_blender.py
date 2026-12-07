"""Keep the user's working 72-bone binding; bind other original meshes to it.

The source farmhand keeps its exact supplied skin weights. Other meshes use a
registered supplied source surface for barycentric weight transfer back
to the untouched low-poly vertices/UVs. The source surface is never exported for those other characters.
"""
from pathlib import Path
import bpy,json,math
from mathutils import Vector,Matrix
from mathutils.bvhtree import BVHTree
from mathutils.geometry import barycentric_transform

root=Path(__file__).resolve().parents[1]
slots=['02_farmhand','03_runner','04_heavy','05_captain','10_priest','11_slinger']
bpy.context.preferences.filepaths.save_version=0
def clear():
 for o in list(bpy.data.objects):bpy.data.objects.remove(o,do_unlink=True)
def bounds(points):return Vector([min(p[i] for p in points) for i in range(3)]),Vector([max(p[i] for p in points) for i in range(3)])
def name(n):return n.replace('mixamorig:','')
clear();source=next((root/'SourceArt/AnimationSource/Walking').glob('*.fbx'));bpy.ops.import_scene.fbx(filepath=str(source))
src_rig=next(o for o in bpy.data.objects if o.type=='ARMATURE');src_mesh=next(o for o in bpy.data.objects if o.type=='MESH')
points=[src_mesh.matrix_world@v.co for v in src_mesh.data.vertices];lo,hi=bounds(points);scale=2/(hi.z-lo.z)
normal=Matrix.Scale(scale,4)@Matrix.Translation(Vector((-(lo.x+hi.x)/2,-(lo.y+hi.y)/2,-lo.z)))
src_vertices=[tuple(normal@p) for p in points];src_faces=[tuple(p.vertices) for p in src_mesh.data.polygons];src_uv=[tuple(v.uv) for v in src_mesh.data.uv_layers.active.data]
src_groups={g.index:name(g.name) for g in src_mesh.vertex_groups}
src_weights=[[(src_groups[g.group],g.weight) for g in v.groups] for v in src_mesh.data.vertices]
bones=[{'name':name(b.name),'parent':name(b.parent.name) if b.parent else None,'head':normal@src_rig.matrix_world@b.head_local,'tail':normal@src_rig.matrix_world@b.tail_local,'z':(normal@src_rig.matrix_world@b.matrix_local).to_3x3().col[2].normalized()} for b in src_rig.data.bones]
src_width=max(v[0] for v in src_vertices)-min(v[0] for v in src_vertices)
core={'Hips','Spine','Spine1','Spine2','Neck','Head'}
for side in ['Left','Right']:core.update(side+n for n in ['Shoulder','Arm','ForeArm','Hand','UpLeg','Leg','Foot','ToeBase'])
report={'source':str(source.relative_to(root)),'source_bones':len(bones),'source_normalization_scale':scale,'source_vertices':len(src_vertices),'source_triangles':len(src_faces),'models':{}}
for slot in slots:
 bpy.ops.wm.open_mainfile(filepath=str(root/'SourceArt/Derived'/slot/'EditableRig.blend'))
 old=next(o for o in bpy.data.objects if o.type=='MESH');original_materials=list(old.data.materials)
 if slot=='02_farmhand':
  data=bpy.data.meshes.new('OriginalMeshySurface');data.from_pydata(src_vertices,[],src_faces);data.update();uv=data.uv_layers.new(name='UVMap')
  for dst,value in zip(uv.data,src_uv):dst.uv=value
  mesh=bpy.data.objects.new('Body',data);bpy.context.collection.objects.link(mesh)
 else:
  mesh=old.copy();mesh.data=old.data.copy();bpy.context.collection.objects.link(mesh);mesh.name='Body';mesh.parent=None;mesh.matrix_world=Matrix.Identity(4);mesh.modifiers.clear();mesh.vertex_groups.clear()
 for o in list(bpy.data.objects):
  if o!=mesh:bpy.data.objects.remove(o,do_unlink=True)
 if not mesh.data.materials:
  for m in original_materials:mesh.data.materials.append(m)
 before=(len(mesh.data.vertices),len(mesh.data.polygons));uv_before=[tuple(x.uv) for x in mesh.data.uv_layers.active.data]
 points=[v.co for v in mesh.data.vertices];lo,hi=bounds(points);width_ratio=(hi.x-lo.x)/src_width
 # Keep the supplied vertical anatomy; fit lateral shoulder/hip spacing to each model.
 fit_x=1 if slot=='02_farmhand' else width_ratio
 arm=bpy.data.armatures.new('MeshyRig72');rig=bpy.data.objects.new('PigstyMeshyRig',arm);bpy.context.collection.objects.link(rig)
 bpy.context.view_layer.objects.active=rig;rig.select_set(True);mesh.select_set(False);bpy.ops.object.mode_set(mode='EDIT')
 for b in bones:
  edit=arm.edit_bones.new(b['name']);edit.head=Vector((b['head'].x*fit_x,b['head'].y,b['head'].z));edit.tail=Vector((b['tail'].x*fit_x,b['tail'].y,b['tail'].z));edit.align_roll(Vector((b['z'].x*fit_x,b['z'].y,b['z'].z)).normalized())
  if b['parent']:edit.parent=arm.edit_bones[b['parent']]
  edit.use_deform=True
 bpy.ops.object.mode_set(mode='OBJECT')
 if slot=='02_farmhand':
  for b in bones:mesh.vertex_groups.new(name=b['name'])
  for v,weights in zip(mesh.data.vertices,src_weights):
   for n,w in weights:mesh.vertex_groups[n].add([v.index],w,'REPLACE')
  method='Exact supplied Meshy weights and supplied animated mesh; normalized uniformly only.'
 else:
  # Transfer the user's known-good skin, rather than infer limb ownership from
  # x/z bands. This keeps nearby outer thighs out of forearm vertex groups.
  coords=[Vector((v[0]*fit_x,v[1],v[2])) for v in src_vertices]
  triangles=[]
  for face in src_faces:
   for i in range(1,len(face)-1):triangles.append((face[0],face[i],face[i+1]))
  tree=BVHTree.FromPolygons(coords,triangles,all_triangles=True)
  for b in bones:mesh.vertex_groups.new(name=b['name'])
  for v in mesh.data.vertices:
   hit,_,index,_=tree.find_nearest(v.co);ids=triangles[index];a,b,c=[coords[i] for i in ids]
   bary=barycentric_transform(hit,a,b,c,Vector((1,0,0)),Vector((0,1,0)),Vector((0,0,1)));values={}
   for i,f in zip(ids,bary):
    for n,w in src_weights[i]:values[n]=values.get(n,0)+w*max(0,float(f))
   chosen=sorted(values.items(),key=lambda x:x[1],reverse=True)[:4];total=sum(w for n,w in chosen)
   if total<=0:raise RuntimeError(slot+': zero transferred weight')
   for n,w in chosen:mesh.vertex_groups[n].add([v.index],w/total,'REPLACE')
  method='Known-good supplied source skin, registered lateral fit, barycentric transfer with four normalized influences; original target geometry and UV unchanged.'
 mesh.parent=rig;mesh.matrix_parent_inverse=Matrix.Identity(4);modifier=mesh.modifiers.new('MeshySkin','ARMATURE');modifier.object=rig
 assert before==(len(mesh.data.vertices),len(mesh.data.polygons)) and uv_before==[tuple(x.uv) for x in mesh.data.uv_layers.active.data]
 assert all(sum(g.weight for g in v.groups)>.99 for v in mesh.data.vertices)
 folder=root/'SourceArt/Derived'/slot;file=folder/'MeshyHumanoid.fbx'
 bpy.ops.object.select_all(action='DESELECT');rig.select_set(True);mesh.select_set(True);bpy.context.view_layer.objects.active=rig
 bpy.ops.export_scene.fbx(filepath=str(file),use_selection=True,object_types={'MESH','ARMATURE'},axis_forward='-Z',axis_up='Y',add_leaf_bones=False,bake_anim=False,use_mesh_modifiers=False)
 bpy.ops.wm.save_as_mainfile(filepath=str(folder/'EditableMeshyRig.blend'))
 report['models'][slot]={'mesh':str(file.relative_to(root)),'bones':len(bones),'vertices':before[0],'triangles':before[1],'uv_preserved':True,'method':method,'lateral_fit':fit_x,'unweighted_vertices':0}
 print('MESHY_BINDING',slot,len(bones),method)
(root/'Saved/Validation/meshy_bindings.json').write_text(json.dumps(report,indent=2))
print('MESHY_BINDINGS_COMPLETE')
