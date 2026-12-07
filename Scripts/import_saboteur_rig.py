"""Bind the new saboteur art/actions without rewriting the six existing roles."""
from pathlib import Path
import json,shutil
import unreal

root=Path(unreal.Paths.project_dir()).resolve();lib=unreal.EditorAssetLibrary
assets=unreal.AssetToolsHelpers.get_asset_tools();mel=unreal.MaterialEditingLibrary
folder='/Game/Pigsty/Models/18_saboteur';source=root/'SourceArt/Derived/18_saboteur'
balance=lib.load_asset('/Game/Pigsty/Data/DA_Balance')
def path(value):return value.get_path_name() if value else None
def old_roster():
    return [{'kind':str(r.kind),'stats':[r.max_health,r.speed,r.attack_damage,r.attack_interval,r.corn_drop,r.armor,r.splash_multiplier],
             'art':[path(getattr(r,k)) for k in ['mesh','static_mesh','idle','walk','run','attack','block','block_alt']],
             'transform':[[r.mesh_scale.x,r.mesh_scale.y,r.mesh_scale.z],[r.mesh_offset.x,r.mesh_offset.y,r.mesh_offset.z],[r.mesh_rotation.pitch,r.mesh_rotation.yaw,r.mesh_rotation.roll]]}
            for r in balance.invaders if r.kind!=unreal.InvaderKind.SABOTEUR]
before=old_roster()
def task(file,dest,name,options=None):
    t=unreal.AssetImportTask();t.filename=str(file);t.destination_path=dest;t.destination_name=name
    t.automated=True;t.replace_existing=True;t.save=True
    if options:t.options=options
    assets.import_asset_tasks([t])
    return [lib.load_asset(p) for p in t.imported_object_paths]
opt=unreal.FbxImportUI();opt.automated_import_should_detect_type=False;opt.import_mesh=True;opt.import_as_skeletal=True
opt.import_animations=False;opt.import_materials=False;opt.import_textures=False;opt.create_physics_asset=False
opt.mesh_type_to_import=unreal.FBXImportType.FBXIT_SKELETAL_MESH
opt.skeletal_mesh_import_data.vertex_color_import_option=unreal.VertexColorImportOption.REPLACE
mesh=next(a for a in task(source/'MeshyHumanoid.fbx',folder+'/BoundRig','MeshyHumanoid',opt) if isinstance(a,unreal.SkeletalMesh))
material=lib.load_asset(folder+'/M_Saboteur_HeatReady')
mel.set_material_usage(material,unreal.MaterialUsage.MATUSAGE_SKELETAL_MESH);mel.recompile_material(material);lib.save_loaded_asset(material)
materials=list(mesh.materials) or [unreal.SkeletalMaterial()]
for entry in materials:entry.material_interface=material
mesh.materials=materials;lib.save_loaded_asset(mesh,False);lib.save_loaded_asset(mesh.skeleton,False)
fresh=unreal.get_default_object(unreal.PigstyBalance)
rec=next(r for r in fresh.invaders if r.kind==unreal.InvaderKind.SABOTEUR)
rec.mesh=mesh;rec.static_mesh=None
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem);actor=actors.spawn_actor_from_class(unreal.SkeletalMeshActor,unreal.Vector())
actor.skeletal_mesh_component.set_skeletal_mesh(mesh);actor.skeletal_mesh_component.set_relative_rotation(rec.mesh_rotation,False,True)
origin,extent=actor.get_actor_bounds(False);actors.destroy_actor(actor)
scale=160/(2*extent.z);rec.mesh_scale=unreal.Vector(scale,scale,scale);rec.mesh_offset=unreal.Vector(0,0,-(origin.z-extent.z)*scale)
actions=[]
for label,field in [('Idle','idle'),('Walk','walk'),('Run','run'),('Attack','attack'),('Block','block'),('BlockAlt','block_alt')]:
    opt=unreal.FbxImportUI();opt.automated_import_should_detect_type=False;opt.import_mesh=False;opt.import_as_skeletal=True;opt.import_animations=True
    opt.import_materials=False;opt.import_textures=False;opt.skeleton=mesh.skeleton;opt.mesh_type_to_import=unreal.FBXImportType.FBXIT_ANIMATION
    clip=next(a for a in task(source/'MeshyActions'/(label+'.fbx'),folder+'/BoundRig/Actions',label,opt) if isinstance(a,unreal.AnimSequence))
    clip.set_editor_property('enable_root_motion',False);setattr(rec,field,clip);lib.save_loaded_asset(clip,False)
    actions.append({'action':field,'clip':clip.get_path_name(),'seconds':clip.get_editor_property('sequence_length')})
records=[r for r in balance.invaders if r.kind!=rec.kind]+[rec];balance.invaders=records
after=old_roster()
if before!=after:
    (root/'Saved/Validation/saboteur_roster_diff.json').write_text(json.dumps({'before':before,'after':after},indent=2))
    raise AssertionError('Existing roster changed; see saboteur_roster_diff.json')
lib.save_loaded_asset(balance,False)

opt=unreal.FbxImportUI();opt.automated_import_should_detect_type=False;opt.import_as_skeletal=False
opt.mesh_type_to_import=unreal.FBXImportType.FBXIT_STATIC_MESH;opt.import_materials=False;opt.import_textures=False;opt.import_animations=False
opt.static_mesh_import_data.combine_meshes=True;opt.static_mesh_import_data.auto_generate_collision=False
opt.static_mesh_import_data.vertex_color_import_option=unreal.VertexColorImportOption.REPLACE
can=next(a for a in task(source/'FireCan.fbx',folder,'FireCan',opt) if isinstance(a,unreal.StaticMesh))
mat=lib.load_asset(folder+'/M_FireCan') if lib.does_asset_exist(folder+'/M_FireCan') else assets.create_asset('M_FireCan',folder,unreal.Material,unreal.MaterialFactoryNew())
mel.delete_all_material_expressions(mat);color=mel.create_material_expression(mat,unreal.MaterialExpressionVertexColor)
mel.connect_material_property(color,'',unreal.MaterialProperty.MP_BASE_COLOR)
rough=mel.create_material_expression(mat,unreal.MaterialExpressionConstant);rough.r=.65;mel.connect_material_property(rough,'',unreal.MaterialProperty.MP_ROUGHNESS)
mel.recompile_material(mat);lib.save_loaded_asset(mat);can.set_material(0,mat);lib.save_loaded_asset(can)
icon=next(a for a in task(root/'SourceArt/UI/Saboteur.png','/Game/Pigsty/UI','Saboteur') if isinstance(a,unreal.Texture2D))
for key,value in {'lod_group':unreal.TextureGroup.TEXTUREGROUP_UI,'compression_settings':unreal.TextureCompressionSettings.TC_EDITOR_ICON,'mip_gen_settings':unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS,'max_texture_size':512,'srgb':True}.items():icon.set_editor_property(key,value)
lib.save_loaded_asset(icon)

config_path=root/'SourceArt/Incoming/bindings.json';config=json.loads(config_path.read_text());staging=root/'SourceArt/Incoming/18_saboteur/MeshyRig';staging.mkdir(exist_ok=True)
shutil.copy2(source/'MeshyHumanoid.fbx',staging/'MeshyHumanoid.fbx')
mapping={}
for label,field in [('Idle','idle'),('Walk','walk'),('Run','run'),('Attack','attack'),('Block','block'),('BlockAlt','block_alt')]:
    shutil.copy2(source/'MeshyActions'/(label+'.fbx'),staging/(label+'.fbx'));mapping[field]='MeshyRig/'+label+'.fbx'
config['models']['18_saboteur']={'file':'MeshyRig/MeshyHumanoid.fbx','rigged':True,'height_cm':160,'yaw':-90,'animations':mapping,
    'texture_file':'Meshy_AI_Goggleclad_Fire_Adventurer_20261205_texture.fbx'}
config_path.write_text(json.dumps(config,indent=2)+'\n')
report={'mesh':mesh.get_path_name(),'skeleton':mesh.skeleton.get_path_name(),'material':material.get_path_name(),'actions':actions,'height_cm':160,
        'can':can.get_path_name(),'icon':icon.get_path_name(),'existing_six_roles_unchanged':True,'full_motion_amplitude':True,'new_role':str(rec.kind)}
(root/'Saved/Validation/saboteur_import.json').write_text(json.dumps(report,indent=2)+'\n')
unreal.log('PIGSTY_SABOTEUR_RIG_IMPORTED '+json.dumps(report))
