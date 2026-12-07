"""Bind the supplied reduced bomb and author inexpensive pulsing emissive fissures."""
from pathlib import Path
import json
import unreal

root=Path(unreal.Paths.project_dir()).resolve();lib=unreal.EditorAssetLibrary;assets=unreal.AssetToolsHelpers.get_asset_tools();mel=unreal.MaterialEditingLibrary
dest='/Game/Pigsty/Accessories/NuclearPumpkin'
def import_asset(file,name,options=None):
    t=unreal.AssetImportTask();t.filename=str(file);t.destination_path=dest;t.destination_name=name;t.automated=True;t.replace_existing=True;t.save=True
    if options:t.options=options
    assets.import_asset_tasks([t])
    return lib.load_asset(t.imported_object_paths[0])
options=unreal.FbxImportUI();options.automated_import_should_detect_type=False;options.import_as_skeletal=False;options.mesh_type_to_import=unreal.FBXImportType.FBXIT_STATIC_MESH
options.import_materials=False;options.import_textures=False;options.import_animations=False;options.static_mesh_import_data.combine_meshes=True;options.static_mesh_import_data.auto_generate_collision=False
mesh=import_asset(root/'SourceArt/Derived/17_nuclear_pumpkin/NuclearPumpkin_Low.fbx','NuclearPumpkin_Low',options)
base=import_asset(next((root/'SourceArt/Incoming/17_nuclear_pumpkin').glob('*_texture.png')),'T_NuclearPumpkinBase')
base.set_editor_property('max_texture_size',1024);base.set_editor_property('srgb',True);lib.save_loaded_asset(base)
mask=import_asset(root/'SourceArt/Derived/17_nuclear_pumpkin/NuclearCracks.png','T_NuclearCracks')
mask.set_editor_property('max_texture_size',256);mask.set_editor_property('srgb',False);mask.set_editor_property('compression_settings',unreal.TextureCompressionSettings.TC_MASKS);lib.save_loaded_asset(mask)
path=dest+'/M_NuclearPumpkin'
mat=lib.load_asset(path) if lib.does_asset_exist(path) else assets.create_asset('M_NuclearPumpkin',dest,unreal.Material,unreal.MaterialFactoryNew());mel.delete_all_material_expressions(mat)
def node(kind,**props):
    n=mel.create_material_expression(mat,getattr(unreal,kind))
    for k,v in props.items():n.set_editor_property(k,v)
    return n
def connect(a,b,pin='',out=''):
    if not mel.connect_material_expressions(a,out,b,pin):raise RuntimeError('Invalid nuclear material link')
def binary(kind,a,b=None,value=None):
    n=node(kind,**({'const_b':value} if value is not None else {}));connect(a,n,'A')
    if b is not None:connect(b,n,'B')
    return n
sample=node('MaterialExpressionTextureSample',texture=base)
mel.connect_material_property(sample,'RGB',unreal.MaterialProperty.MP_BASE_COLOR)
rough=node('MaterialExpressionConstant',r=.65);mel.connect_material_property(rough,'',unreal.MaterialProperty.MP_ROUGHNESS)
r=node('MaterialExpressionComponentMask',r=True,g=False,b=False,a=False);connect(sample,r,out='RGB')
g=node('MaterialExpressionComponentMask',r=False,g=True,b=False,a=False);connect(sample,g,out='RGB')
orange=binary('MaterialExpressionSubtract',binary('MaterialExpressionSubtract',r,g),value=.12)
orange=binary('MaterialExpressionMultiply',orange,value=6)
gate=node('MaterialExpressionSaturate');connect(orange,gate)
cracks=node('MaterialExpressionTextureSample',texture=mask,sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
mask_r=node('MaterialExpressionComponentMask',r=True,g=False,b=False,a=False);connect(cracks,mask_r,out='RGB')
fissures=binary('MaterialExpressionMultiply',gate,mask_r)
time=node('MaterialExpressionTime')
def pulse(rate,weight):
    sine=node('MaterialExpressionSine');connect(binary('MaterialExpressionMultiply',time,value=rate),sine)
    absolute=node('MaterialExpressionAbs');connect(sine,absolute)
    return binary('MaterialExpressionMultiply',absolute,value=weight)
beat=binary('MaterialExpressionAdd',pulse(1.4,.7),pulse(3.1,.3));beat=binary('MaterialExpressionAdd',beat,value=.15)
shutter=node('MaterialExpressionSine');connect(binary('MaterialExpressionMultiply',time,value=2),shutter)
threshold=binary('MaterialExpressionSubtract',shutter,value=.4)
clamped=node('MaterialExpressionSaturate');connect(threshold,clamped)
timed_flash=node('MaterialExpressionCeil');connect(clamped,timed_flash)
use_fuse=node('MaterialExpressionScalarParameter',parameter_name='UseFuse',default_value=0)
manual_flash=node('MaterialExpressionScalarParameter',parameter_name='Flash',default_value=1)
inverse=node('MaterialExpressionOneMinus');connect(use_fuse,inverse)
flash=binary('MaterialExpressionAdd',binary('MaterialExpressionMultiply',timed_flash,inverse),binary('MaterialExpressionMultiply',manual_flash,use_fuse))
glow=node('MaterialExpressionScalarParameter',parameter_name='Glow',default_value=.08)
color=node('MaterialExpressionConstant3Vector',constant=unreal.LinearColor(.045,1,.12,1))
crack_energy=binary('MaterialExpressionMultiply',binary('MaterialExpressionMultiply',fissures,beat),glow)
flash_mask=binary('MaterialExpressionAdd',binary('MaterialExpressionMultiply',fissures,value=24),binary('MaterialExpressionMultiply',gate,value=1.8))
energy=binary('MaterialExpressionAdd',crack_energy,binary('MaterialExpressionMultiply',flash_mask,flash))
emissive=binary('MaterialExpressionMultiply',energy,color);mel.connect_material_property(emissive,'',unreal.MaterialProperty.MP_EMISSIVE_COLOR)
mel.recompile_material(mat);lib.save_loaded_asset(mat)
for i in range(max(1,len(mesh.static_materials))):mesh.set_material(i,mat)
lib.save_loaded_asset(mesh)
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem);actor=actors.spawn_actor_from_class(unreal.StaticMeshActor,unreal.Vector());actor.static_mesh_component.set_static_mesh(mesh);origin,extent=actor.get_actor_bounds(False);actors.destroy_actor(actor)
scale=84/(2*max(extent.x,extent.y,extent.z))
balance=lib.load_asset('/Game/Pigsty/Data/DA_Balance');balance.nuclear_warhead_mesh=mesh;balance.nuclear_warhead_scale=unreal.Vector(scale,scale,scale);balance.nuclear_warhead_offset=unreal.Vector(-origin.x*scale,-origin.y*scale,-(origin.z-extent.z)*scale)
records=list(balance.defenses);mortar=next(s for s in records if s.kind==unreal.DefenseKind.PUMPKIN_MORTAR);fresh=next(s for s in unreal.get_default_object(unreal.PigstyBalance).defenses if s.kind==mortar.kind)
mortar.evolution_a_cost=fresh.evolution_a_cost;mortar.tier_four_a=fresh.tier_four_a;balance.defenses=records;lib.save_loaded_asset(balance,False)
report=json.loads((root/'Saved/Validation/nuclear_pumpkin_reduction.json').read_text());report.update({'asset':mesh.get_path_name(),'base_texture_max_size':1024,'crack_mask_size':256,'cracks_only_on_orange_preserving_black_trefoil':True,'model_max_dimension_cm':84,'evolution_cost':mortar.evolution_a_cost,'chance':mortar.tier_four_a.nuclear_chance,'damage':mortar.tier_four_a.nuclear_damage,'radius':mortar.tier_four_a.nuclear_radius,'delay':mortar.tier_four_a.nuclear_delay,'source_textures_unchanged':True})
(root/'Saved/Validation/nuclear_pumpkin_import.json').write_text(json.dumps(report,indent=2)+'\n')
unreal.log('PIGSTY_NUCLEAR_PUMPKIN_READY')
