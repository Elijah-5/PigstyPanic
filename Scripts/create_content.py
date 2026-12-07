"""Run inside UE's Python editor commandlet. Safe to rerun; preserves edited balance data."""
from pathlib import Path
import unreal

root = Path(unreal.Paths.project_dir()).resolve()
assets = unreal.AssetToolsHelpers.get_asset_tools()
library = unreal.EditorAssetLibrary
for directory in ("/Game/Maps", "/Game/Pigsty/Materials", "/Game/Pigsty/Data", "/Game/Pigsty/Audio", "/Game/Pigsty/UI"):
    library.make_directory(directory)

material_path = "/Game/Pigsty/Materials/M_Farm"
if not library.does_asset_exist(material_path):
    material = assets.create_asset("M_Farm", "/Game/Pigsty/Materials", unreal.Material, unreal.MaterialFactoryNew())
    color = unreal.MaterialEditingLibrary.create_material_expression(material, unreal.MaterialExpressionVectorParameter, -300, 0)
    color.set_editor_property("parameter_name", "Tint")
    color.set_editor_property("default_value", unreal.LinearColor(.5, .6, .3, 1))
    roughness = unreal.MaterialEditingLibrary.create_material_expression(material, unreal.MaterialExpressionConstant, -300, 140)
    roughness.set_editor_property("r", .85)
    unreal.MaterialEditingLibrary.connect_material_property(color, "", unreal.MaterialProperty.MP_BASE_COLOR)
    unreal.MaterialEditingLibrary.connect_material_property(roughness, "", unreal.MaterialProperty.MP_ROUGHNESS)
    unreal.MaterialEditingLibrary.recompile_material(material)
    library.save_loaded_asset(material)

if not library.does_asset_exist("/Game/Pigsty/Materials/M_Sky"):
    sky = assets.create_asset("M_Sky", "/Game/Pigsty/Materials", unreal.Material, unreal.MaterialFactoryNew())
    sky.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    sky.set_editor_property("two_sided", True)
    color = unreal.MaterialEditingLibrary.create_material_expression(sky, unreal.MaterialExpressionVectorParameter, -250, 0)
    color.set_editor_property("parameter_name", "SkyColor")
    color.set_editor_property("default_value", unreal.LinearColor(.25, .45, .65, 1))
    unreal.MaterialEditingLibrary.connect_material_property(color, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    unreal.MaterialEditingLibrary.recompile_material(sky)
    library.save_loaded_asset(sky)

if not library.does_asset_exist("/Game/Pigsty/Data/DA_Balance"):
    factory = unreal.DataAssetFactory()
    factory.set_editor_property("data_asset_class", unreal.PigstyBalance)
    balance = assets.create_asset("DA_Balance", "/Game/Pigsty/Data", unreal.PigstyBalance, factory)
    library.save_loaded_asset(balance)

if not library.does_asset_exist("/Game/Maps/Farm"):
    world = unreal.EditorLoadingAndSavingUtils.new_blank_map(False)
    start = unreal.EditorLevelLibrary.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(100, 300, 60))
    start.set_actor_label("Pig spawn")
    unreal.EditorLoadingAndSavingUtils.save_map(world, "/Game/Maps/Farm")

tasks = []
for file in sorted((root / "SourceArt/Audio").glob("*.wav")):
    if library.does_asset_exist("/Game/Pigsty/Audio/" + file.stem):
        continue
    task = unreal.AssetImportTask()
    task.filename = str(file)
    task.destination_path = "/Game/Pigsty/Audio"
    task.automated = True
    task.save = True
    task.replace_existing = False
    tasks.append(task)
if tasks:
    assets.import_asset_tasks(tasks)
for name in ("music_prepare", "music_combat", "ambience"):
    sound = library.load_asset("/Game/Pigsty/Audio/" + name) if library.does_asset_exist("/Game/Pigsty/Audio/" + name) else None
    if sound:
        sound.set_editor_property("looping", True)
        library.save_loaded_asset(sound)
unreal.log("PIGSTY_CONTENT_READY: Farm, M_Farm, DA_Balance, audio")
