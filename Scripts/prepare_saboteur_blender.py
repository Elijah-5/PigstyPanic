"""Author a constrained UV material repair and soft exercise blush.

The generated repair is composited by a native Blender UV-plane material. This
script authors 3D geometry/material nodes; it does not paint source image pixels.
"""
from pathlib import Path
import hashlib
import json
import math
import sys
import bpy
from mathutils import Vector

root = Path(__file__).resolve().parents[1]
source = root / 'SourceArt/Incoming/18_saboteur'
out = root / 'SourceArt/Derived/18_saboteur'
report_dir = root / 'Saved/Validation/saboteur_texture'
out.mkdir(parents=True, exist_ok=True)
report_dir.mkdir(parents=True, exist_ok=True)
bpy.context.preferences.filepaths.save_version = 0
bpy.ops.object.select_all(action='SELECT')
bpy.ops.object.delete(use_global=False)
bpy.ops.import_scene.fbx(filepath=str(next(source.glob('*.fbx'))))
obj = next(o for o in bpy.context.scene.objects if o.type == 'MESH')
bpy.context.view_layer.objects.active = obj
bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
obj.name = 'Saboteur_HeatReady'
original_vertices = [tuple(v.co) for v in obj.data.vertices]
original_uvs = [tuple(v.uv) for v in obj.data.uv_layers.active.data]
obj.data.calc_loop_triangles()
original_tris = len(obj.data.loop_triangles)
original_loops = len(obj.data.loops)
original_image = bpy.data.images.load(str(next(source.glob('*_texture.png'))), check_existing=False)
original_image.colorspace_settings.name = 'sRGB'
repair_image = bpy.data.images.load(str(out / 'AI_RepairSource.png'), check_existing=False)
repair_image.colorspace_settings.name = 'sRGB'

# A full UV plane allows a source-preserving atlas render, including gutters.
# Only the narrow repair rectangle can use the AI source; all other areas keep
# the original atlas. Skin color gating protects the small silver accessory.
obj.hide_render = True
bpy.ops.mesh.primitive_plane_add(size=2)
plane = bpy.context.object
material = bpy.data.materials.new('ConstrainedUVRepair')
material.use_nodes = True
nodes = material.node_tree.nodes
nodes.clear()
links = material.node_tree.links
def node(kind, **kwargs):
    n = nodes.new(kind)
    for key, value in kwargs.items():
        setattr(n, key, value)
    return n
def math_node(op, a, b):
    n = node('ShaderNodeMath', operation=op)
    for i, value in enumerate((a, b)):
        if isinstance(value, (float, int)):
            n.inputs[i].default_value = value
        else:
            links.new(value, n.inputs[i])
    return n.outputs[0]
orig = node('ShaderNodeTexImage', image=original_image, interpolation='Closest')
ai = node('ShaderNodeTexImage', image=repair_image, interpolation='Linear')
coords = node('ShaderNodeTexCoord')
xy = node('ShaderNodeSeparateXYZ')
links.new(coords.outputs['UV'], xy.inputs[0])
def ramp(value, low, high):
    n = node('ShaderNodeMapRange', interpolation_type='SMOOTHERSTEP', clamp=True)
    links.new(value, n.inputs['Value'])
    n.inputs['From Min'].default_value = low
    n.inputs['From Max'].default_value = high
    return n.outputs['Result']
feather = 4 / 2048
mask = ramp(xy.outputs['X'], 970/2048, 970/2048 + feather)
for edge in [
    ramp(xy.outputs['X'], 1082/2048, 1082/2048 - feather),
    ramp(xy.outputs['Y'], 1-582/2048, 1-582/2048 + feather),
    ramp(xy.outputs['Y'], 1-486/2048, 1-486/2048 - feather),
]:
    mask = math_node('MULTIPLY', mask, edge)
rgb = node('ShaderNodeSeparateColor', mode='RGB')
links.new(orig.outputs['Color'], rgb.inputs[0])
for key in [
    math_node('GREATER_THAN', math_node('SUBTRACT', rgb.outputs['Red'], rgb.outputs['Green']), .15),
    math_node('GREATER_THAN', math_node('SUBTRACT', rgb.outputs['Green'], rgb.outputs['Blue']), .065),
]:
    mask = math_node('MULTIPLY', mask, key)
mix = node('ShaderNodeMixRGB', blend_type='MIX')
links.new(mask, mix.inputs[0])
links.new(orig.outputs['Color'], mix.inputs[1])
links.new(ai.outputs['Color'], mix.inputs[2])
emit = node('ShaderNodeEmission')
links.new(mix.outputs[0], emit.inputs['Color'])
surface = node('ShaderNodeOutputMaterial')
links.new(emit.outputs[0], surface.inputs['Surface'])
plane.data.materials.append(material)
camera_data = bpy.data.cameras.new('AtlasCamera')
camera = bpy.data.objects.new('AtlasCamera', camera_data)
bpy.context.collection.objects.link(camera)
camera.location = (0, 0, 3)
camera.rotation_euler = (0, 0, 0)
camera_data.type = 'ORTHO'
camera_data.ortho_scale = 2
scene = bpy.context.scene
scene.camera = camera
scene.render.engine = 'CYCLES'
scene.cycles.device = 'CPU'
scene.cycles.samples = 1
scene.cycles.pixel_filter_type = 'BOX'
scene.cycles.filter_width = .01
scene.render.resolution_x = 2048
scene.render.resolution_y = 2048
scene.render.resolution_percentage = 100
scene.render.image_settings.file_format = 'PNG'
scene.render.image_settings.color_mode = 'RGB'
scene.render.image_settings.color_depth = '8'
scene.render.dither_intensity = 0
scene.view_settings.view_transform = 'Standard'
scene.view_settings.look = 'None'
scene.view_settings.exposure = 0
scene.view_settings.gamma = 1
# Composite over the untouched image on its native pixel grid. Camera ray
# sampling may shift atlas-edge texels; this prevents those changes everywhere
# outside the small UV repair, including island gutters and face details.
scene.use_nodes = True
comp = scene.node_tree
comp.nodes.clear()
raw = comp.nodes.new('CompositorNodeImage')
raw.image = original_image
rendered = comp.nodes.new('CompositorNodeRLayers')
box = comp.nodes.new('CompositorNodeBoxMask')
box.inputs['Position'].default_value = ((970+1082)/2/2048, 1-(486+582)/2/2048)
box.inputs['Size'].default_value = ((1082-970)/2048, (582-486)/2048)
cmix = comp.nodes.new('CompositorNodeMixRGB')
cmix.blend_type = 'MIX'
comp.links.new(box.outputs['Mask'], cmix.inputs[0])
comp.links.new(raw.outputs['Image'], cmix.inputs[1])
comp.links.new(rendered.outputs['Image'], cmix.inputs[2])
composite = comp.nodes.new('CompositorNodeComposite')
comp.links.new(cmix.outputs[0], composite.inputs['Image'])
fixed_path = out / 'Saboteur_BaseColor_Fixed.png'
scene.render.filepath = str(fixed_path)
if '--reuse-repair' not in sys.argv:
    bpy.ops.render.render(write_still=True)
elif not fixed_path.exists():
    raise RuntimeError('No repaired atlas to reuse')
# Restore surface data in the same UV patch as well: the exported normal and
# roughness maps contain the edges of the unwanted rectangular backing.
skin_key = node('ShaderNodeTexImage', image=original_image, interpolation='Closest')
links.new(skin_key.outputs['Color'], rgb.inputs[0])
for label, suffix, flat in [
    ('Normal', '_normal.png', (.5,.5,1,1)),
    ('Roughness', '_roughness.png', (.86,.86,.86,1)),
]:
    path = out/('Saboteur_'+label+'_Fixed.png')
    refresh = label=='Roughness' and '--refresh-roughness' in sys.argv
    if '--reuse-repair' in sys.argv and path.exists() and not refresh:
        continue
    data_image = bpy.data.images.load(str(next(source.glob('*'+suffix))), check_existing=False)
    data_image.colorspace_settings.name = 'Non-Color'
    orig.image = data_image
    raw.image = data_image
    for old_link in list(mix.inputs[2].links):
        links.remove(old_link)
    mix.inputs[2].default_value = flat
    scene.view_settings.view_transform = 'Raw'
    scene.render.filepath = str(path)
    bpy.ops.render.render(write_still=True)
scene.view_settings.view_transform = 'Standard'
bpy.data.objects.remove(plane, do_unlink=True)
obj.hide_render = False

# Heat tint is vertex data, so the underlying repaired atlas stays reusable.
import numpy as np
pixels = np.array(original_image.pixels[:], dtype=np.float32).reshape(2048, 2048, 4)
def skin_at(uv):
    x = min(2047, max(0, int(uv.x*2048)))
    y = min(2047, max(0, int(uv.y*2048)))
    r, g, b = pixels[y, x, :3]
    return r > .7 and g > .38 and b > .25 and r > g*1.15 and g > b*1.1
def gaussian(x, z, cx, cz, sx, sz):
    return math.exp(-.5*((x-cx)/sx)**2 - .5*((z-cz)/sz)**2)
for old_color in list(obj.data.color_attributes):
    obj.data.color_attributes.remove(old_color)
colors = obj.data.color_attributes.new(name='GameColor', type='FLOAT_COLOR', domain='CORNER')
heat_loops = 0
for loop in obj.data.loops:
    p = obj.data.vertices[loop.vertex_index].co
    uv = obj.data.uv_layers.active.data[loop.index].uv
    heat = 0
    if p.y < -.06 and p.z > .43 and skin_at(uv):
        heat = max(
            gaussian(p.x, p.z, -.085, .535, .055, .038),
            gaussian(p.x, p.z, .085, .535, .055, .038),
            .65*gaussian(p.x, p.z, -.17, .62, .035, .045),
            .65*gaussian(p.x, p.z, .17, .62, .035, .045),
        )
    if heat > .01:
        heat_loops += 1
    colors.data[loop.index].color = (1, 1-.26*heat, 1-.10*heat, 1)
obj.data.color_attributes.active_color = colors

fixed = bpy.data.images.load(str(fixed_path), check_existing=False)
fixed.colorspace_settings.name = 'sRGB'
material = bpy.data.materials.new('M_Saboteur_HeatReady')
material.use_nodes = True
nodes = material.node_tree.nodes
nodes.clear()
links = material.node_tree.links
base = nodes.new('ShaderNodeTexImage')
base.image = fixed
color = nodes.new('ShaderNodeVertexColor')
color.layer_name = 'GameColor'
multiply = nodes.new('ShaderNodeMixRGB')
multiply.blend_type = 'MULTIPLY'
multiply.inputs[0].default_value = 1
links.new(base.outputs['Color'], multiply.inputs[1])
links.new(color.outputs['Color'], multiply.inputs[2])
bsdf = nodes.new('ShaderNodeBsdfPrincipled')
links.new(multiply.outputs[0], bsdf.inputs['Base Color'])
bsdf.inputs['Roughness'].default_value = .62
for suffix, pin in [('_roughness.png', 'Roughness'), ('_metallic.png', 'Metallic')]:
    sample = nodes.new('ShaderNodeTexImage')
    path = out/'Saboteur_Roughness_Fixed.png' if pin=='Roughness' else next(source.glob('*'+suffix))
    sample.image = bpy.data.images.load(str(path), check_existing=False)
    sample.image.colorspace_settings.name = 'Non-Color'
    links.new(sample.outputs['Color'], bsdf.inputs[pin])
normal_texture = nodes.new('ShaderNodeTexImage')
normal_texture.image = bpy.data.images.load(str(out/'Saboteur_Normal_Fixed.png'), check_existing=False)
normal_texture.image.colorspace_settings.name = 'Non-Color'
normal_map = nodes.new('ShaderNodeNormalMap')
links.new(normal_texture.outputs['Color'], normal_map.inputs['Color'])
links.new(normal_map.outputs['Normal'], bsdf.inputs['Normal'])
surface = nodes.new('ShaderNodeOutputMaterial')
links.new(bsdf.outputs[0], surface.inputs['Surface'])
obj.data.materials.clear()
obj.data.materials.append(material)

# The final art direction removes all sweat geometry and keeps blush only.
if any(tuple(obj.data.vertices[i].co) != co for i, co in enumerate(original_vertices)):
    raise RuntimeError('Original body geometry changed')
if any(tuple(obj.data.uv_layers.active.data[i].uv) != uv for i, uv in enumerate(original_uvs)):
    raise RuntimeError('Original body UV coordinates changed')
obj.data.calc_loop_triangles()
body_uv_hash = hashlib.sha256(str(original_uvs).encode()).hexdigest()
report = {'original_triangles': original_tris, 'prepared_triangles': len(obj.data.loop_triangles),
          'added_sweat_triangles': 0, 'material_slots': len(obj.data.materials),
          'original_vertices_unchanged': True, 'original_uvs_unchanged': True, 'original_uv_sha256': body_uv_hash,
          'heat_colored_loops': heat_loops, 'vertex_color_layers': len(obj.data.color_attributes),
          'sweat': [], 'blush_tint': {'green_reduction': .26, 'blue_reduction': .10}, 'source_rigged': False,
          'repair_uv_pixel_bounds_top_left': [966, 482, 1086, 586], 'repair_feather_pixels': 4,
          'ai_repair_is_local_only': True, 'original_source_retained': True}
bpy.ops.object.select_all(action='DESELECT')
obj.select_set(True)
bpy.context.view_layer.objects.active = obj
bpy.ops.export_scene.fbx(filepath=str(out/'Saboteur_HeatReady.fbx'), use_selection=True,
    object_types={'MESH'}, add_leaf_bones=False, bake_anim=False, axis_forward='-Z', axis_up='Y',
    apply_unit_scale=True, path_mode='COPY', embed_textures=False)
bpy.ops.export_scene.gltf(filepath=str(out/'Saboteur_HeatReady.glb'), export_format='GLB',
    use_selection=True, export_materials='EXPORT', export_vertex_color='ACTIVE')
bpy.ops.file.pack_all()
bpy.ops.wm.save_as_mainfile(filepath=str(out/'Saboteur_HeatReady.blend'))
(report_dir/'preparation.json').write_text(json.dumps(report, indent=2)+'\n')
print('SABOTEUR_PREPARED', json.dumps(report))
