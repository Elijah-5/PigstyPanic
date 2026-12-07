"""Shared tier-IV/V materials and five tiny authored accessories. No balance mutations.
Weapon masks use actor-wide continuous projection; original model UV atlases stay intact.
"""
from pathlib import Path
import unreal,json,os
root=Path(unreal.Paths.project_dir()).resolve();lib=unreal.EditorAssetLibrary;assets=unreal.AssetToolsHelpers.get_asset_tools();mel=unreal.MaterialEditingLibrary;dest='/Game/Pigsty/Evolution';folder=root/'SourceArt/Handcrafted/Tier5Evolution'
ONLY={x for x in os.environ.get('PIGSTY_IMPORT_SLOTS','').split(',') if x}
for name in ['LivingSapVeins','SolarFissures']:
 if ONLY and lib.does_asset_exist(dest+'/T_'+name):continue
 t=unreal.AssetImportTask();t.filename=str(root/'SourceArt/FX/Tier5'/(name+'.png'));t.destination_path=dest;t.destination_name='T_'+name;t.factory=unreal.TextureFactory();t.automated=True;t.replace_existing=True;t.save=False;assets.import_asset_tasks([t]);tex=lib.load_asset(dest+'/T_'+name);assert tex
 tex.set_editor_property('srgb',False);tex.set_editor_property('max_texture_size',512);tex.set_editor_property('address_x',unreal.TextureAddress.TA_WRAP);tex.set_editor_property('address_y',unreal.TextureAddress.TA_WRAP);lib.save_loaded_asset(tex,False)
ONLY={x for x in os.environ.get('PIGSTY_IMPORT_SLOTS','').split(',') if x}
paths={'Corn':'/Game/Pigsty/Models/07_corn_launcher/Textures/Meshy_AI_Cob_Cannon_20261205_texture','Pumpkin':'/Game/Pigsty/Models/08_pumpkin_mortar/Textures/Meshy_AI_Pumpkin_Cannon_20261205_texture','Hive':'/Game/Pigsty/Models/13_beehive/Textures/Meshy_AI_Golden_Honey_Hive_20261205_texture','Focus':'/Game/Pigsty/Accessories/MeshyKit/T_LeafFocus','Repeat':'/Game/Pigsty/Accessories/MeshyKit/T_RepeatBarrel','Briar':'/Game/Pigsty/Accessories/MeshyKit/T_BriarRail'}
# One texture mask is shared across solar wood grain, amber seeds and crimson roots.
common='''float3 weights=pow(abs(N),4);weights/=max(.001,weights.x+weights.y+weights.z);
float mask=smoothstep(.6,.96,Mask);float pulse=.78+.22*sin(Clock*1.8);
float l=dot(Tex,float3(.3,.59,.11));float contrast=.65+.45*l;
float green=smoothstep(.015,.08,Tex.g-Tex.r);
float yellow=smoothstep(.12,.25,Tex.g)*(1-green)*step(Tex.b,Tex.g*.65);
float orange=smoothstep(.08,.2,Tex.r-Tex.g)*step(Tex.b,Tex.g*.75);
float3 col=float3(.2,.12,.035);float energy=0;
'''
styles={
'SolarBody':('Corn','LivingSapVeins',"col=lerp(lerp(float3(.15,.045,.018),float3(1,.65,.12),yellow),float3(.018,.23,.145),green)*contrast; col=lerp(col,float3(1,.83,.35),mask*yellow*.48);energy=mask*yellow*.2*pulse;"),
'SolarBase':('Corn','LivingSapVeins',"col=lerp(float3(.115,.038,.017)*contrast,float3(.72,.30,.025),mask*.60);energy=mask*.10*pulse;"),
'HarvestBody':('Corn','LivingSapVeins',"col=lerp(lerp(float3(.14,.043,.021),float3(.92,.49,.055),yellow),float3(.025,.16,.07),green)*contrast;"),
'HarvestBase':('Corn','LivingSapVeins',"col=lerp(float3(.12,.035,.019)*contrast,float3(.83,.31,.025),mask*.7);energy=mask*.09*pulse;"),
'CoronaBody':('Pumpkin','SolarFissures',"col=lerp(lerp(float3(.065,.037,.026),float3(.72,.115,.012),orange),float3(.08,.20,.015),green)*contrast; col=lerp(col,float3(1,.81,.31),mask*orange);energy=mask*orange*2.4*pulse;"),
'CoronaBase':('Pumpkin','SolarFissures',"col=lerp(float3(.12,.039,.016)*contrast,float3(.9,.49,.075),mask*.85);energy=mask*.55*pulse;"),
'FlowerBody':('Pumpkin','LivingSapVeins',"col=lerp(lerp(float3(.11,.035,.023),float3(.68,.11,.035),orange),float3(.055,.24,.065),green)*contrast;col=lerp(col,float3(1,.53,.06),mask*orange*.85);energy=mask*orange*.25*pulse;"),
'FlowerBase':('Pumpkin','LivingSapVeins',"col=lerp(float3(.15,.045,.021)*contrast,float3(.48,.20,.028),mask*.7);"),
'BulwarkStraw':(None,'LivingSapVeins',"float grain=.83+.17*sin(P.x*.23+sin(P.y*.035)*2);col=lerp(float3(.82,.47,.075)*grain,float3(.12,.40,.29),mask*.72);energy=mask*.055*pulse;"),
'BulwarkWood':(None,'LivingSapVeins',"col=lerp(float3(.15,.045,.024),float3(.10,.36,.25),mask*.75);energy=mask*.10*pulse;"),
'BriarStraw':(None,'LivingSapVeins',"float moss=smoothstep(-.1,.7,sin(P.x*.045)+sin(P.z*.06));col=lerp(float3(.34,.095,.025),float3(.19,.26,.035),moss*.65);col=lerp(col,float3(.49,.035,.023),mask);energy=mask*.075*pulse;"),
'BriarWood':(None,'LivingSapVeins',"col=lerp(float3(.21,.044,.025),float3(.44,.035,.018),mask*.8);energy=mask*.05*pulse;"),
'SanctuaryBody':('Hive','LivingSapVeins',"col=lerp(float3(.045,.019,.006),float3(.86,.65,.30),smoothstep(.055,.16,l))*(.85+.15*l);col=lerp(col,float3(.82,.31,.018),mask*.5);energy=mask*.05*pulse;"),
'SanctuaryWood':('Hive','LivingSapVeins',"col=lerp(float3(.15,.055,.02)*contrast,float3(.69,.31,.035),mask*.5);"),
'FocusSolar':('Focus','LivingSapVeins',"col=lerp(float3(.95,.50,.035),float3(.018,.23,.145),green)*contrast;col=lerp(col,float3(1,.76,.17),mask*green*.35);"),
'RepeatHarvest':('Repeat','LivingSapVeins',"col=lerp(float3(.94,.49,.055),float3(.024,.145,.065),green)*contrast;col=lerp(col,float3(.28,.095,.035),(1-green)*(1-yellow)*.7);"),
'BriarHook':('Briar','LivingSapVeins',"float red=smoothstep(.02,.1,Tex.r-Tex.g);col=lerp(float3(.14,.23,.025),float3(.42,.018,.028),red)*contrast;energy=red*.04*pulse;"),
'PumpkinAmber':(None,'LivingSapVeins',"col=lerp(float3(.73,.15,.018),float3(1,.52,.055),mask*.75);energy=mask*.10*pulse;"),
'RootStone':(None,'LivingSapVeins',"col=lerp(float3(.27,.25,.15),float3(.1,.42,.28),mask*.85);energy=mask*.12*pulse;"),
'JadeLeaf':(None,'LivingSapVeins',"col=lerp(float3(.018,.25,.14),float3(.58,.36,.035),mask*.75);energy=mask*.04*pulse;"),
'Calyx':(None,'LivingSapVeins',"col=lerp(float3(.055,.21,.03),float3(.28,.43,.055),mask*.6);"),
'GoldCrystal':(None,'LivingSapVeins',"col=float3(.95,.65,.19);energy=.28+.13*pulse;"),
'SolarHalo':(None,'LivingSapVeins',"col=float3(1,.65,.16);energy=.75+.4*pulse;"),
'Copper':(None,'LivingSapVeins',"col=float3(.34,.105,.042);"),
'DarkWood':(None,'LivingSapVeins',"col=float3(.13,.042,.018);"),
'VentEnergy':(None,'LivingSapVeins',"col=float3(.9,.32,.02);energy=.45+.4*pulse;"),
# Four-stage surfaces keep the original palette; energy is a fraction of tier V.
'IVSolarBody':('Corn','LivingSapVeins',"col=Tex;col=lerp(col,float3(1,.78,.13),mask*yellow*.15);energy=mask*yellow*.035*pulse;"),
'IVSolarBase':('Corn','LivingSapVeins',"col=lerp(Tex,float3(.82,.39,.045),mask*.16);energy=mask*.025*pulse;"),
'IVCoronaBody':('Pumpkin','SolarFissures',"col=lerp(Tex,float3(1,.65,.11),mask*orange*.16);energy=mask*orange*.06*pulse;"),
'IVFlowerBody':('Pumpkin','LivingSapVeins',"col=lerp(Tex,float3(.95,.4,.03),mask*orange*.12);energy=mask*orange*.025*pulse;"),
'IVSanctuaryBody':('Hive','LivingSapVeins',"col=Tex;energy=mask*.012*pulse;"),
}
styles['IVBulwarkStraw']=(None,'LivingSapVeins',"col=float3(.85,.51,.09);col=lerp(col,float3(.38,.45,.10),mask*.12);energy=mask*.012*pulse;")
styles['IVBriarStraw']=(None,'LivingSapVeins',"col=lerp(float3(.79,.43,.075),float3(.42,.19,.025),mask*.22);energy=mask*.01*pulse;")
styles['IVHalo']=(None,'LivingSapVeins',"col=float3(.85,.52,.09);energy=.08+.025*pulse;")
styles['IVWallWood']=(None,'LivingSapVeins',"col=float3(.28,.105,.036);energy=mask*.008*pulse;")
styles['HoneyGold']=(None,'LivingSapVeins',"col=float3(.64,.30,.035);energy=.035;")
styles['HoneyAmber']=(None,'LivingSapVeins',"col=float3(.80,.29,.016);energy=.04;")
materials={}
def make(name,source,maskname,code):
 path=dest+'/M_'+name
 if ONLY and name not in ONLY:
  cached=lib.load_asset(path);assert cached,name;return cached
 m=lib.load_asset(path) if lib.does_asset_exist(path) else assets.create_asset('M_'+name,dest,unreal.Material,unreal.MaterialFactoryNew());mel.delete_all_material_expressions(m)
 def node(cls,**props):
  n=mel.create_material_expression(m,getattr(unreal,cls))
  for k,v in props.items():n.set_editor_property(k,v)
  return n
 def link(a,out,b,pin):assert mel.connect_material_expressions(a,out,b,pin),pin
 def custom(code,inputs,kind):
  n=node('MaterialExpressionCustom',code=code,output_type=kind);ins=[]
  for key,_,_ in inputs:i=unreal.CustomInput();i.set_editor_property('input_name',key);ins.append(i)
  n.set_editor_property('inputs',ins)
  for key,a,out in inputs:link(a,out,n,key)
  return n
 continuous=name in {'SolarBody','SolarBase','HarvestBody','HarvestBase','CoronaBody','CoronaBase','FlowerBody','FlowerBase','FocusSolar','RepeatHarvest','PumpkinAmber','IVSolarBody','IVSolarBase','IVCoronaBody','IVFlowerBody'}
 clock=node('MaterialExpressionTime');tex=node('MaterialExpressionTextureSample',texture=lib.load_asset(paths[source])) if source else node('MaterialExpressionConstant3Vector',constant=unreal.LinearColor(.65,.65,.65,1))
 masktex=lib.load_asset(dest+'/T_'+maskname)
 if continuous:
  world=node('MaterialExpressionWorldPosition');origin=node('MaterialExpressionActorPositionWS');pos=node('MaterialExpressionSubtract');link(world,'',pos,'A');link(origin,'',pos,'B');normal=node('MaterialExpressionConstant3Vector',constant=unreal.LinearColor(0,0,1,1))
  # A SINGLE actor-wide projection, independent of vertex normals and mesh pivots.
  # Adjacent faces/components evaluate the exact same texture coordinate at an edge.
  uv=custom('return float2(P.x+P.y*.48,P.z+P.y*.28)*.0043+float2(.23,.37);',[('P',pos,'')],unreal.CustomMaterialOutputType.CMOT_FLOAT2)
  blend=node('MaterialExpressionTextureSample',texture=masktex,sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR);link(uv,'',blend,'UVs');mask_output='R'
 else:
  local=node('MaterialExpressionPreSkinnedPosition');pos=node('MaterialExpressionVertexInterpolator');link(local,'',pos,'');normal=node('MaterialExpressionPixelNormalWS');samples=[]
  for axes in ['yz','xz','xy']:
   uv=custom('return P.'+axes+'*.007+float2(.23,.37);',[('P',pos,'')],unreal.CustomMaterialOutputType.CMOT_FLOAT2);sample=node('MaterialExpressionTextureSample',texture=masktex,sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR);link(uv,'',sample,'UVs');samples.append(sample)
  blend=custom('float3 w=pow(abs(N),4);w/=max(.001,w.x+w.y+w.z);return dot(float3(A,B,C),w);',[('N',normal,''),('A',samples[0],'R'),('B',samples[1],'R'),('C',samples[2],'R')],unreal.CustomMaterialOutputType.CMOT_FLOAT1);mask_output=''
 # Continuous level sets keep a consistent narrow width across every face.
 # Large source-mask junctions are used by the unchanged wall/hive themes; on
 # weapons they were too broad for the thin wooden frame.
 linecode=''
 if continuous:
  linecode='float f=(P.x+P.y*.48)*.04+.75*sin(P.z*.032);mask=1-smoothstep(.035,.10,abs(sin(f)));'
  if maskname=='SolarFissures':linecode='float f=(P.x+P.y*.46)*.034+.72*sin(P.z*.035);float h=P.z*.041+.58*sin(P.x*.032+P.y*.018);mask=max(1-smoothstep(.035,.11,abs(sin(f))),1-smoothstep(.025,.085,abs(sin(h))));'
 o=custom(common+linecode+code+'return float4(col,energy);',[('Tex',tex,'RGB' if source else ''),('P',pos,''),('N',normal,''),('Mask',blend,mask_output),('Clock',clock,'')],unreal.CustomMaterialOutputType.CMOT_FLOAT4)
 rgb=node('MaterialExpressionComponentMask',r=True,g=True,b=True,a=False);link(o,'',rgb,'');alpha=node('MaterialExpressionComponentMask',r=False,g=False,b=False,a=True);link(o,'',alpha,'')
 assert mel.connect_material_property(rgb,'',unreal.MaterialProperty.MP_BASE_COLOR);glow=node('MaterialExpressionMultiply');link(rgb,'',glow,'A');link(alpha,'',glow,'B');assert mel.connect_material_property(glow,'',unreal.MaterialProperty.MP_EMISSIVE_COLOR)
 rough=node('MaterialExpressionConstant',r=.57);assert mel.connect_material_property(rough,'',unreal.MaterialProperty.MP_ROUGHNESS)
 if name in ['JadeLeaf','Calyx','GoldCrystal']:m.set_editor_property('two_sided',True)
 mel.recompile_material(m);assert lib.save_loaded_asset(m,False);return m
for name,(s,mask,code) in styles.items():materials[name]=make(name,s,mask,code)
# Minimal procedural hex coating: single shader, no extra geometry grid or bitmap.
# Cell size is broad enough to read at normal gameplay zoom.
hexcode='''float2 q=P.xy*.045;float2 r=float2(1.732,1);float2 a=fmod(abs(q),r)-r*.5;float2 b=fmod(abs(q-r*.5),r)-r*.5;float2 gv=dot(a,a)<dot(b,b)?a:b;float d=max(dot(abs(gv),normalize(float2(1,1.732))),abs(gv.x));float rim=smoothstep(.42,.47,d);col=lerp(float3(.95,.73,.33),float3(.73,.28,.015),rim*.55);energy=rim*.07*pulse;'''
materials['HoneyCell']=make('HoneyCell',None,'LivingSapVeins',hexcode)
# One shared translucent two-triangle halo, gently animated entirely in the shader.
if not ONLY or 'SanctuaryAura' in ONLY:
 name='M_SanctuaryAura';path=dest+'/'+name;m=lib.load_asset(path) if lib.does_asset_exist(path) else assets.create_asset(name,dest,unreal.Material,unreal.MaterialFactoryNew());mel.delete_all_material_expressions(m);m.set_editor_property('blend_mode',unreal.BlendMode.BLEND_TRANSLUCENT);m.set_editor_property('shading_model',unreal.MaterialShadingModel.MSM_UNLIT);m.set_editor_property('two_sided',True)
 uv=mel.create_material_expression(m,unreal.MaterialExpressionTextureCoordinate);clock=mel.create_material_expression(m,unreal.MaterialExpressionTime);custom=mel.create_material_expression(m,unreal.MaterialExpressionCustom)
 custom.set_editor_property('code',"float2 p=UV-.5;float r=length(p);float2 q=p*9;float2 cell=float2(1.732,1);float2 a=q-cell*floor(q/cell+.5);float2 b=q-cell*(floor((q-cell*.5)/cell+.5)+.5);float2 g=dot(a,a)<dot(b,b)?a:b;float d=max(dot(abs(g),float2(.8660254,.5)),abs(g.y));float grid=smoothstep(.45,.49,d);float wave=pow(saturate(.5+.5*sin(r*40-Clock*1.5)),8);return saturate((grid*.17+wave*.07)*smoothstep(.48,.20,r));")
 custom.set_editor_property('output_type',unreal.CustomMaterialOutputType.CMOT_FLOAT1);ins=[]
 for key in ['UV','Clock']:i=unreal.CustomInput();i.set_editor_property('input_name',key);ins.append(i)
 custom.set_editor_property('inputs',ins);assert mel.connect_material_expressions(uv,'',custom,'UV');assert mel.connect_material_expressions(clock,'',custom,'Clock');assert mel.connect_material_property(custom,'',unreal.MaterialProperty.MP_OPACITY)
 color=mel.create_material_expression(m,unreal.MaterialExpressionConstant3Vector);color.set_editor_property('constant',unreal.LinearColor(.18,.8,.36,1));assert mel.connect_material_property(color,'',unreal.MaterialProperty.MP_EMISSIVE_COLOR);mel.recompile_material(m);assert lib.save_loaded_asset(m,False);materials['SanctuaryAura']=m
unreal.SystemLibrary.execute_console_command(unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world(),'Interchange.FeatureFlags.Import.OBJ 0')
rows=[]
for name in ['EvolutionLeaf','CalyxLeaf','RootStone','SolarHalo','HoneyRiver']:
 if ONLY and name not in ONLY:continue
 t=unreal.AssetImportTask();t.factory=unreal.FbxFactory();t.filename=str(folder/(name+'.obj'));t.destination_path=dest;t.destination_name=name;t.automated=True;t.replace_existing=True;t.save=False
 ui=unreal.FbxImportUI();ui.automated_import_should_detect_type=False;ui.import_as_skeletal=False;ui.mesh_type_to_import=unreal.FBXImportType.FBXIT_STATIC_MESH;ui.import_materials=False;ui.import_textures=False;ui.static_mesh_import_data.combine_meshes=True;ui.static_mesh_import_data.convert_scene=False;ui.static_mesh_import_data.convert_scene_unit=False;ui.static_mesh_import_data.auto_generate_collision=False;ui.static_mesh_import_data.normal_import_method=unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS;t.options=ui;assets.import_asset_tasks([t]);m=lib.load_asset(dest+'/'+name);assert m
 for i,s in enumerate(m.static_materials):m.set_material(i,materials['HoneyAmber' if name=='HoneyRiver' else 'RootStone' if name=='RootStone' else 'SolarHalo' if name=='SolarHalo' else 'GoldCrystal' if str(s.material_slot_name)=='Edge' else 'Calyx' if name=='CalyxLeaf' else 'JadeLeaf'])
 assert lib.save_loaded_asset(m,False);rows.append({'mesh':name,'triangles':m.get_static_mesh_description(0).get_triangle_count()})
out=root/'Saved/Validation/tier5-evolution';out.mkdir(parents=True,exist_ok=True);(out/'asset-import.json').write_text(json.dumps({'shared_materials':list(materials),'meshes':rows,'new_lights':0,'gameplay_data_modified':False,'imagegen_masks_max_size':512},indent=2)+'\n');unreal.log('PIGSTY_EVOLUTION_ASSETS_READY '+json.dumps(rows))
