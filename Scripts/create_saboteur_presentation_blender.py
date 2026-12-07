"""Render a real-model UI portrait and author a tiny single-material fire can."""
from pathlib import Path
import math,json
import bpy
from mathutils import Vector

root=Path(__file__).resolve().parents[1]
folder=root/'SourceArt/Derived/18_saboteur'
bpy.context.preferences.filepaths.save_version=0
bpy.ops.wm.open_mainfile(filepath=str(folder/'EditableMeshyRig.blend'))
scene=bpy.context.scene;scene.use_nodes=False
camera_data=bpy.data.cameras.new('PortraitCamera');camera=bpy.data.objects.new('PortraitCamera',camera_data);bpy.context.collection.objects.link(camera)
target=Vector((0,0,1.65));camera.location=(0,-4,1.65);camera.rotation_euler=(target-camera.location).to_track_quat('-Z','Y').to_euler();camera_data.type='ORTHO';camera_data.ortho_scale=.80;scene.camera=camera
scene.render.engine='CYCLES';scene.cycles.device='CPU';scene.cycles.samples=16
scene.render.resolution_x=scene.render.resolution_y=1024;scene.render.resolution_percentage=100;scene.render.film_transparent=True
scene.render.image_settings.file_format='PNG';scene.render.image_settings.color_mode='RGBA'
scene.world.use_nodes=True;scene.world.node_tree.nodes['Background'].inputs['Color'].default_value=(.8,.85,1,1);scene.world.node_tree.nodes['Background'].inputs['Strength'].default_value=.8
for label,pos,energy in [('Key',(-2,-3,4),180),('Fill',(2,-2,2),120)]:
    data=bpy.data.lights.new(label,'AREA');data.energy=energy;data.shape='DISK';data.size=4
    light=bpy.data.objects.new(label,data);bpy.context.collection.objects.link(light);light.location=pos;light.rotation_euler=(target-light.location).to_track_quat('-Z','Y').to_euler()
scene.view_settings.view_transform='Standard';scene.view_settings.look='None';scene.view_settings.exposure=0;scene.view_settings.gamma=1
portrait=root/'SourceArt/UI/Saboteur.png';scene.render.filepath=str(portrait);bpy.ops.render.render(write_still=True)
portrait.with_suffix('.render.json').write_text(json.dumps({'origin':'Native Blender render of supplied rigged model','model':'SourceArt/Derived/18_saboteur/EditableMeshyRig.blend','width':1024,'height':1024,'transparent':True,'aspect_ratio_preserved':True},indent=2)+'\n')

for obj in list(bpy.data.objects):bpy.data.objects.remove(obj,do_unlink=True)
verts=[];faces=[];tints=[]
def ring(radius,z):
    ids=[]
    for i in range(8):
        angle=2*math.pi*i/8;ids.append(len(verts));verts.append((radius*math.cos(angle),radius*math.sin(angle),z))
    return ids
def shape(rings,color):
    rows=[ring(r,z) for r,z in rings]
    for i in range(len(rows)-1):
        for j in range(8):faces.append((rows[i][j],rows[i][(j+1)%8],rows[i+1][(j+1)%8],rows[i+1][j]));tints.append(color)
    faces.extend([tuple(reversed(rows[0])),tuple(rows[-1])]);tints.extend([color,color])
shape([(.065,-.14),(.085,-.11),(.085,.08),(.065,.12)],(.92,.25,.035,1))
shape([(.048,.12),(.048,.18)],(.16,.09,.045,1))
# A few cream triangles make a readable flame label, without a texture or font.
start=len(verts)
for x,z in [(-.028,-.035),(-.032,.003),(-.005,.055),(.005,.025),(.025,.043),(.033,-.009),(.015,-.04),(0,-.018)]:verts.append((x,-.0858,z))
for i in range(1,7):faces.append((start,start+i,start+i+1));tints.append((1,.88,.59,1))
mesh=bpy.data.meshes.new('FireCan');mesh.from_pydata(verts,[],faces);mesh.update();obj=bpy.data.objects.new('FireCan',mesh);bpy.context.collection.objects.link(obj)
color=mesh.color_attributes.new(name='Color',type='FLOAT_COLOR',domain='CORNER')
for f,tint in zip(mesh.polygons,tints):
    for i in f.loop_indices:color.data[i].color=tint
mesh.color_attributes.active_color=color
mat=bpy.data.materials.new('FireCan_Vertex');mat.use_nodes=True;n=mat.node_tree.nodes.new('ShaderNodeVertexColor');n.layer_name='Color';mat.node_tree.links.new(n.outputs['Color'],mat.node_tree.nodes['Principled BSDF'].inputs['Base Color']);mat.node_tree.nodes['Principled BSDF'].inputs['Roughness'].default_value=.65;mesh.materials.append(mat)
bpy.ops.object.select_all(action='DESELECT');obj.select_set(True);bpy.context.view_layer.objects.active=obj
bpy.ops.export_scene.fbx(filepath=str(folder/'FireCan.fbx'),use_selection=True,object_types={'MESH'},axis_forward='-Z',axis_up='Y',add_leaf_bones=False,bake_anim=False)
bpy.ops.wm.save_as_mainfile(filepath=str(folder/'FireCan.blend'));mesh.calc_loop_triangles()
report={'triangles':len(mesh.loop_triangles),'materials':1,'textures':0,'meshy_budget':0,'portrait':'SourceArt/UI/Saboteur.png'}
(root/'Saved/Validation/saboteur_presentation.json').write_text(json.dumps(report,indent=2)+'\n');print('SABOTEUR_PRESENTATION',json.dumps(report))
