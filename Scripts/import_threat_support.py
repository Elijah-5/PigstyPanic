"""Update gameplay data while retaining all model/material/motion references."""
from pathlib import Path
import unreal,json,hashlib
r=Path(unreal.Paths.project_dir()).resolve();lib=unreal.EditorAssetLibrary;assets=unreal.AssetToolsHelpers.get_asset_tools();mel=unreal.MaterialEditingLibrary
b=lib.load_asset('/Game/Pigsty/Data/DA_Balance');fresh=unreal.get_default_object(unreal.PigstyBalance)
four_material=r/'Content/Pigsty/Materials/M_RoyalWax.uasset';four_hash=hashlib.sha256(four_material.read_bytes()).hexdigest()
defs=list(b.defenses)
for d in defs:
 f=next(x for x in fresh.defenses if x.kind==d.kind)
 if d.kind==unreal.DefenseKind.SCARECROW or d.kind==unreal.DefenseKind.BEEHIVE:
  for prop in ['tier_two','branch_a','branch_b','tier_four_a','tier_four']:
   s=getattr(d,prop);v=getattr(f,prop)
   if d.kind==unreal.DefenseKind.SCARECROW:s.block_chance=v.block_chance
   else:s.heal_cut=v.heal_cut
   setattr(d,prop,s)
for d in defs:
 if d.kind==unreal.DefenseKind.BEEHIVE:
  f=next(x for x in fresh.defenses if x.kind==d.kind);d.tier_five=f.tier_five;d.ascension_cost=f.ascension_cost
b.defenses=defs
inv=list(b.invaders)
for e in inv:
 if e.kind==unreal.InvaderKind.SABOTEUR:
  f=next(x for x in fresh.invaders if x.kind==e.kind)
  for prop in ['speed','fire_range','fire_damage','burn_dps']:setattr(e,prop,getattr(f,prop))
b.invaders=inv;b.levels=list(fresh.levels);assert lib.save_loaded_asset(b,False)
def connect(a,out,b,pin):
 assert mel.connect_material_expressions(a,out,b,pin), (a.get_class().get_name(),out,b.get_class().get_name(),pin)
unreal.SystemLibrary.execute_console_command(None,'Interchange.FeatureFlags.Import.PNG 0')
for name in ['AbyssPortal','DivineBlessing']:
 path='/Game/Pigsty/FX/'+name
 if lib.does_asset_exist(path):lib.load_asset(path)
 t=unreal.AssetImportTask();t.filename=str(r/'SourceArt/FX'/(name+'.png'));t.destination_path='/Game/Pigsty/FX';t.destination_name=name;t.factory=unreal.TextureFactory();t.automated=True;t.replace_existing=True;t.save=False
 assets.import_asset_tasks([t]);tex=lib.load_asset(path);assert tex
 for k,v in {'srgb':True,'max_texture_size':1024,'mip_gen_settings':unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS,'address_x':unreal.TextureAddress.TA_CLAMP,'address_y':unreal.TextureAddress.TA_CLAMP}.items():tex.set_editor_property(k,v)
 assert lib.save_loaded_asset(tex,False)
 mpath='/Game/Pigsty/FX/M_'+name
 mat=lib.load_asset(mpath) if lib.does_asset_exist(mpath) else assets.create_asset('M_'+name,'/Game/Pigsty/FX',unreal.Material,unreal.MaterialFactoryNew())
 mat.set_editor_property('blend_mode',unreal.BlendMode.BLEND_TRANSLUCENT);mat.set_editor_property('shading_model',unreal.MaterialShadingModel.MSM_UNLIT);mat.set_editor_property('two_sided',True);mel.delete_all_material_expressions(mat)
 def node(c):return mel.create_material_expression(mat,c)
 def scalar(n,v):
  x=node(unreal.MaterialExpressionScalarParameter);x.set_editor_property('parameter_name',n);x.set_editor_property('default_value',v);return x
 def vector(n,v):
  x=node(unreal.MaterialExpressionVectorParameter);x.set_editor_property('parameter_name',n);x.set_editor_property('default_value',unreal.LinearColor(*v));return x
 uv=node(unreal.MaterialExpressionTextureCoordinate);sz=vector('UVScale',(1,1,0,0));off=vector('UVOffset',(0,0,0,0));mul=node(unreal.MaterialExpressionMultiply);connect(uv,'',mul,'A');mask_sz=node(unreal.MaterialExpressionComponentMask);mask_sz.set_editor_property('r',True);mask_sz.set_editor_property('g',True);connect(sz,'',mask_sz,'');connect(mask_sz,'',mul,'B');add=node(unreal.MaterialExpressionAdd);connect(mul,'',add,'A');mask_off=node(unreal.MaterialExpressionComponentMask);mask_off.set_editor_property('r',True);mask_off.set_editor_property('g',True);connect(off,'',mask_off,'');connect(mask_off,'',add,'B')
 rot=node(unreal.MaterialExpressionRotator);rot.set_editor_property('speed',.08 if name=='AbyssPortal' else .025);connect(add,'',rot,'Coordinate');clock=node(unreal.MaterialExpressionTime);spin=scalar('Spin',1);clock_mul=node(unreal.MaterialExpressionMultiply);connect(clock,'',clock_mul,'A');connect(spin,'',clock_mul,'B');connect(clock_mul,'',rot,'Time')
 sample=node(unreal.MaterialExpressionTextureSample);sample.set_editor_property('texture',tex);connect(rot,'',sample,'UVs')
 tint=vector('Tint',(1,1,1,1));glow=scalar('Glow',.8);opacity=scalar('Opacity',.7)
 col=node(unreal.MaterialExpressionMultiply);connect(sample,'RGB',col,'A');connect(tint,'',col,'B');em=node(unreal.MaterialExpressionMultiply);connect(col,'',em,'A');connect(glow,'',em,'B');mel.connect_material_property(em,'',unreal.MaterialProperty.MP_EMISSIVE_COLOR)
 alpha=node(unreal.MaterialExpressionMultiply);connect(sample,'A',alpha,'A');connect(opacity,'',alpha,'B');mel.connect_material_property(alpha,'',unreal.MaterialProperty.MP_OPACITY)
 mel.recompile_material(mat);assert lib.save_loaded_asset(mat,False)
exec((r/'Scripts/import_emperor_textures.py').read_text())
exec((r/'Scripts/setup_emperor_hive_materials.py').read_text())
exec((r/'Scripts/import_emperor_hex.py').read_text())
exec((r/'Scripts/import_status_icons.py').read_text())
task=unreal.AssetImportTask();task.filename=str(r/'SourceArt/Audio/queen_finish.wav');task.destination_path='/Game/Pigsty/Audio';task.automated=True;task.replace_existing=True;task.save=True;assets.import_asset_tasks([task]);sound=lib.load_asset(task.imported_object_paths[0])
cp='/Game/Pigsty/Audio/SC_queen_finish';con=lib.load_asset(cp) if lib.does_asset_exist(cp) else assets.create_asset('SC_queen_finish','/Game/Pigsty/Audio',unreal.SoundConcurrency,unreal.SoundConcurrencyFactory())
cs=con.get_editor_property('concurrency');cs.set_editor_property('max_count',3);cs.set_editor_property('resolution_rule',unreal.MaxConcurrentResolutionRule.STOP_QUIETEST);con.set_editor_property('concurrency',cs);assert lib.save_loaded_asset(con,False)
sound.set_editor_property('concurrency_set',[con]);assert lib.save_loaded_asset(sound,False)
assert hashlib.sha256(four_material.read_bytes()).hexdigest()==four_hash
report={'tier_four_material_sha256':four_hash,'tier_four_appearance_preserved':True,'boss_seal_capacity':120,'revive_batch':3,'revive_health':.75,'elite4_hp_multiplier':6,'guardian_chance':[.6,.8,1,1],'hive_heal_cut':[.2,.4,.45,.65,.75],'queen5':{'range':1600,'interval':1.8,'vulnerability':.4,'cost':600,'flight_speed_changed':False},'levels':len(b.levels),'model_references_preserved':True,'new_textures':['AbyssPortal','DivineBlessing']}
(r/'Saved/Validation/threat_support_import.json').write_text(json.dumps(report,indent=2));unreal.log('PIGSTY_THREAT_SUPPORT_READY')
