"""Render neutral upper-body material previews; never edit texture pixels."""
from pathlib import Path
import argparse
import sys
import bpy
from mathutils import Vector

root = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser()
parser.add_argument('--texture')
parser.add_argument('--name', default='before')
parser.add_argument('--prepared', action='store_true')
parser.add_argument('--lit', action='store_true')
args = parser.parse_args(sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else [])
source = root / 'SourceArt/Incoming/18_saboteur'
out = root / 'Saved/Validation/saboteur_texture'
out.mkdir(parents=True, exist_ok=True)
if args.prepared:
    bpy.ops.wm.open_mainfile(filepath=str(root/'SourceArt/Derived/18_saboteur/Saboteur_HeatReady.blend'))
else:
    bpy.ops.object.select_all(action='SELECT')
    bpy.ops.object.delete(use_global=False)
    bpy.ops.import_scene.fbx(filepath=str(next(source.glob('*.fbx'))))
obj = next(o for o in bpy.context.scene.objects if o.type == 'MESH')
bpy.context.view_layer.objects.active = obj
bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
texture = Path(args.texture) if args.texture else next(source.glob('*_texture.png'))
material = obj.data.materials[0] if args.prepared else bpy.data.materials.new('SaboteurPreview')
material.use_nodes = True
nodes = material.node_tree.nodes
if args.prepared:
    signal = next(n for n in nodes if n.type == 'MIX_RGB').outputs[0]
else:
    nodes.clear()
    sample = nodes.new('ShaderNodeTexImage')
    sample.image = bpy.data.images.load(str(texture.resolve()), check_existing=False)
    sample.interpolation = 'Linear'
    signal = sample.outputs['Color']
    obj.data.materials.clear()
    obj.data.materials.append(material)
if not args.lit:
    emit = nodes.new('ShaderNodeEmission')
    material.node_tree.links.new(signal, emit.inputs['Color'])
    output = next((n for n in nodes if n.type=='OUTPUT_MATERIAL'), None) or nodes.new('ShaderNodeOutputMaterial')
    material.node_tree.links.new(emit.outputs[0], output.inputs['Surface'])
camera_data = bpy.data.cameras.new('MaterialCheckCamera')
camera = bpy.data.objects.new('MaterialCheckCamera', camera_data)
bpy.context.collection.objects.link(camera)
camera.location = (0, -3, .48)
target = Vector((0, -.03, .48))
camera.rotation_euler = (target - camera.location).to_track_quat('-Z', 'Y').to_euler()
camera_data.type = 'ORTHO'
camera_data.ortho_scale = 1.1
scene = bpy.context.scene
scene.use_nodes = False
scene.camera = camera
scene.render.engine = 'CYCLES'
scene.cycles.device = 'CPU'
scene.cycles.samples = 8
scene.render.resolution_x = 1100
scene.render.resolution_y = 1100
scene.render.resolution_percentage = 100
scene.render.image_settings.file_format = 'PNG'
scene.render.film_transparent = False
scene.world.color = (.8, .8, .8)
if args.lit:
    scene.world.use_nodes = True
    scene.world.node_tree.nodes['Background'].inputs['Color'].default_value = (.8,.85,1,1)
    scene.world.node_tree.nodes['Background'].inputs['Strength'].default_value = .8
    for label, pos, energy in [('Key',(-2,-3,4),180),('Fill',(2,-2,2),120),('Back',(0,2,3),80)]:
        light_data = bpy.data.lights.new(label, 'AREA')
        light_data.energy = energy
        light_data.shape = 'DISK'
        light_data.size = 4
        light = bpy.data.objects.new(label, light_data)
        bpy.context.collection.objects.link(light)
        light.location = pos
        light.rotation_euler = (target-light.location).to_track_quat('-Z','Y').to_euler()
scene.view_settings.view_transform = 'Standard'
scene.view_settings.look = 'None'
scene.view_settings.exposure = 0
scene.view_settings.gamma = 1
scene.render.filepath = str(out / (args.name + '_upperbody.png'))
bpy.ops.render.render(write_still=True)
print('SABOTEUR_RENDER', scene.render.filepath)
