"""Run in UE via editor_task.py. Imports an explicit manifest; never generates or pays for models."""
from pathlib import Path
import json
import os
import unreal

root = Path(unreal.Paths.project_dir()).resolve()
manifest = root / "SourceArt/Incoming/bindings.json"
if not manifest.exists():
    raise RuntimeError("Copy bindings.example.json to bindings.json and name the FBX files to import.")
config = json.loads(manifest.read_text(encoding="utf-8"))
allowed = {"01_pig", "02_farmhand", "03_runner", "04_heavy", "05_captain", "06_pigsty", "07_corn_launcher", "08_pumpkin_mortar", "09_corn_patch", "10_priest", "11_slinger", "12_mud_sprinkler", "13_beehive", "14_bee"}
if not set(config.get("models", {})).issubset(allowed): raise RuntimeError("Unknown model slot")
selected=set(filter(None,os.environ.get('PIGSTY_IMPORT_SLOTS','').split(',')))
library = unreal.EditorAssetLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()
balance = library.load_asset("/Game/Pigsty/Data/DA_Balance")
if not balance:
    raise RuntimeError("Run create_content.py first.")
report_path=root/'Saved/Validation/mesh_import.json'
report = json.loads(report_path.read_text()) if selected and report_path.exists() else []

def material_for(slot, filename):
    folder = root / "SourceArt/Incoming" / slot
    stem = Path(filename).stem
    imported = {}
    for suffix, channel in (("", "base"), ("_normal", "normal"), ("_roughness", "roughness"), ("_metallic", "metallic")):
        file = folder / (stem + suffix + ".png")
        if not file.exists(): continue
        task = unreal.AssetImportTask()
        task.filename = str(file); task.destination_path = "/Game/Pigsty/Models/" + slot + "/Textures"
        task.destination_name = "T_" + slot + "_" + channel
        task.automated = True; task.replace_existing = True; task.save = True
        tools.import_asset_tasks([task])
        texture = next((library.load_asset(p) for p in task.imported_object_paths if isinstance(library.load_asset(p), unreal.Texture2D)), None)
        if not texture: raise RuntimeError(f"Texture import failed: {file}")
        texture.set_editor_property("max_texture_size", 2048 if channel=="base" and slot in {"02_farmhand","03_runner","04_heavy","05_captain","10_priest","11_slinger"} else 1024)
        if channel != "base": texture.set_editor_property("srgb", False)
        if channel == "normal": texture.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP)
        elif channel != "base": texture.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_MASKS)
        library.save_loaded_asset(texture); imported[channel] = texture
    path = "/Game/Pigsty/Models/" + slot
    name = "M_" + slot
    material = library.load_asset(path + "/" + name) if library.does_asset_exist(path + "/" + name) else None
    if not material: material = tools.create_asset(name, path, unreal.Material, unreal.MaterialFactoryNew())
    else: unreal.MaterialEditingLibrary.delete_all_material_expressions(material)
    channels = {"base": unreal.MaterialProperty.MP_BASE_COLOR, "normal": unreal.MaterialProperty.MP_NORMAL,
                "roughness": unreal.MaterialProperty.MP_ROUGHNESS, "metallic": unreal.MaterialProperty.MP_METALLIC}
    for index, (channel, texture) in enumerate(imported.items()):
        sample = unreal.MaterialEditingLibrary.create_material_expression(material, unreal.MaterialExpressionTextureSample, -400, index * 180)
        sample.set_editor_property("texture", texture)
        sample.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL if channel == "normal" else
                                   unreal.MaterialSamplerType.SAMPLERTYPE_COLOR if channel == "base" else unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
        unreal.MaterialEditingLibrary.connect_material_property(sample, "RGB" if channel in {"base", "normal"} else "R", channels[channel])
    unreal.MaterialEditingLibrary.recompile_material(material); library.save_loaded_asset(material)
    return material

def resolve_file(slot, relative):
    base = (root / "SourceArt/Incoming" / slot).resolve()
    path = (base / relative).resolve()
    if base not in path.parents or path.suffix.lower() != ".fbx" or not path.is_file():
        raise RuntimeError(f"Expected an existing FBX inside {base}: {relative}")
    return path

def import_fbx(slot, filename, skeletal, skeleton=None, animation_only=False):
    file = resolve_file(slot, filename)
    destination = "/Game/Pigsty/Models/" + slot
    library.make_directory(destination)
    options = unreal.FbxImportUI()
    options.set_editor_property("automated_import_should_detect_type", False)
    options.set_editor_property("import_mesh", not animation_only)
    options.set_editor_property("import_as_skeletal", skeletal)
    options.set_editor_property("create_physics_asset", False)
    options.set_editor_property("import_animations", skeletal)
    options.set_editor_property("import_materials", False)
    options.set_editor_property("import_textures", False)
    options.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_ANIMATION if animation_only else
                                unreal.FBXImportType.FBXIT_SKELETAL_MESH if skeletal else unreal.FBXImportType.FBXIT_STATIC_MESH)
    if skeleton: options.set_editor_property("skeleton", skeleton)
    if not skeletal:
        options.static_mesh_import_data.set_editor_property("combine_meshes", True)
    task = unreal.AssetImportTask()
    task.filename = str(file); task.destination_path = destination
    task.automated = True; task.save = True; task.replace_existing = True; task.options = options
    tools.import_asset_tasks([task])
    assets = [library.load_asset(path) for path in task.imported_object_paths]
    return [asset for asset in assets if asset]

def transform_for(mesh, skeletal, height):
    # Measure a temporary editor actor, then remove it without saving a level change.
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    actor = actors.spawn_actor_from_class(unreal.SkeletalMeshActor if skeletal else unreal.StaticMeshActor,
                                         unreal.Vector(0, 0, 0))
    component = actor.skeletal_mesh_component if skeletal else actor.static_mesh_component
    if skeletal:
        component.set_skeletal_mesh(mesh);component.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION);component.set_editor_property("component_use_fixed_skel_bounds",True)
    else: component.set_static_mesh(mesh)
    origin, extent = actor.get_actor_bounds(False)
    actors.destroy_actor(actor)
    if extent.z <= .001: raise RuntimeError("Imported mesh has zero height.")
    scale = height / (2 * extent.z)
    return unreal.Vector(scale, scale, scale), unreal.Vector(0, 0, -(origin.z - extent.z) * scale)

for slot, entry in config.get("models", {}).items():
    if selected and slot not in selected: continue
    character = slot in {"01_pig", "02_farmhand", "03_runner", "04_heavy", "05_captain", "10_priest", "11_slinger"}
    skeletal = character and bool(entry.get("rigged", True))
    imported = import_fbx(slot, entry["file"], skeletal)
    mesh_class = unreal.SkeletalMesh if skeletal else unreal.StaticMesh
    meshes = [asset for asset in imported if isinstance(asset, mesh_class)]
    if len(meshes) != 1:
        raise RuntimeError(f"{slot}: expected one mesh, got {len(meshes)}. Export one combined character per slot.")
    mesh = meshes[0]
    if skeletal:
        if not mesh.skeleton: raise RuntimeError(slot + ': imported skeletal mesh has no skeleton')
        library.save_loaded_asset(mesh.skeleton,False)
        mesh.set_editor_property('physics_asset',None)
    material = material_for(slot, entry.get("texture_file",entry["file"]))
    if skeletal:
        unreal.MaterialEditingLibrary.set_material_usage(material,unreal.MaterialUsage.MATUSAGE_SKELETAL_MESH)
        unreal.MaterialEditingLibrary.recompile_material(material);library.save_loaded_asset(material)
        materials = list(mesh.get_editor_property("materials"))
        for part in materials: part.set_editor_property("material_interface", material)
        mesh.set_editor_property("materials", materials)
    else:
        for index in range(mesh.get_num_sections(0)): mesh.set_material(index, material)
    library.save_loaded_asset(mesh)
    scale, offset = transform_for(mesh, skeletal, float(entry.get("height_cm", 160)))
    animations = {"idle": None, "walk": None, "run": None, "attack": None,"block":None,"block_alt":None}
    for action, filename in entry.get("animations", {}).items():
        if action not in animations: raise RuntimeError(f"Unknown animation action: {action}")
        clips = [asset for asset in import_fbx(slot, filename, True, mesh.skeleton, True)
                 if isinstance(asset, unreal.AnimSequence)]
        if len(clips) != 1: raise RuntimeError(f"{slot}/{action}: expected one animation clip.")
        animations[action] = clips[0]
    if slot == "01_pig":
        balance.set_editor_property("pig_mesh" if skeletal else "pig_static_mesh", mesh)
        balance.set_editor_property("pig_static_mesh" if skeletal else "pig_mesh", None)
        balance.set_editor_property("pig_mesh_scale", scale); balance.set_editor_property("pig_mesh_offset", offset)
        balance.set_editor_property("pig_mesh_rotation", unreal.Rotator(pitch=0, yaw=float(entry.get("yaw", -90)), roll=0))
        for action in ("idle", "walk", "run"):
            if animations[action]: balance.set_editor_property("pig_" + action, animations[action])
    elif slot == "06_pigsty":
        balance.set_editor_property("sty_mesh", mesh)
        balance.set_editor_property("sty_mesh_scale", scale); balance.set_editor_property("sty_mesh_offset", offset)
    elif slot == "14_bee":
        balance.bee_mesh=mesh;balance.bee_scale=scale;balance.bee_offset=offset
        balance.bee_rotation=unreal.Rotator(pitch=0,yaw=float(entry.get('yaw',-90)),roll=0)
    elif slot in {"07_corn_launcher", "08_pumpkin_mortar", "09_corn_patch", "12_mud_sprinkler", "13_beehive"}:
        array = list(balance.get_editor_property("defenses"))
        kind = {"09_corn_patch":unreal.DefenseKind.CORN_PATCH,"07_corn_launcher":unreal.DefenseKind.CORN_LAUNCHER,"08_pumpkin_mortar":unreal.DefenseKind.PUMPKIN_MORTAR,"12_mud_sprinkler":unreal.DefenseKind.MUD_SPRINKLER,"13_beehive":unreal.DefenseKind.BEEHIVE}[slot]
        record = next(record for record in array if record.kind == kind)
        record.mesh = mesh; record.mesh_scale = scale; record.mesh_offset = offset
        record.mesh_rotation = unreal.Rotator(pitch=float(entry.get("pitch",0)), yaw=float(entry.get("yaw", 0)), roll=0)
        balance.set_editor_property("defenses", array)
    else:
        mapping = {"02_farmhand": unreal.InvaderKind.FARMHAND, "03_runner": unreal.InvaderKind.RUNNER,
                   "04_heavy": unreal.InvaderKind.HEAVY, "05_captain": unreal.InvaderKind.CAPTAIN, "10_priest": unreal.InvaderKind.PRIEST, "11_slinger": unreal.InvaderKind.SLINGER}
        array = list(balance.get_editor_property("invaders"))
        record = next(record for record in array if record.kind == mapping[slot])
        record.set_editor_property("mesh" if skeletal else "static_mesh", mesh)
        record.set_editor_property("static_mesh" if skeletal else "mesh", None)
        record.mesh_scale = scale; record.mesh_offset = offset
        record.mesh_rotation = unreal.Rotator(pitch=0, yaw=float(entry.get("yaw", -90)), roll=0)
        for action in ("idle", "walk", "attack", "block", "block_alt", "run"):
            if animations[action]: record.set_editor_property(action, animations[action])
        balance.set_editor_property("invaders", array)
    library.save_directory('/Game/Pigsty/Models/'+slot,False,True)
    report=[r for r in report if r['slot']!=slot]
    report.append({"slot": slot, "mesh": mesh.get_path_name(), "height_cm": entry.get("height_cm", 160),
                   "animations": {action: clip.get_path_name() for action, clip in animations.items() if clip},
                   "warning": "Check skeleton, feet, facing, cloth clipping and actual animation playback in game."})
    unreal.log("PIGSTY_IMPORTED " + slot + " -> " + mesh.get_path_name())
library.save_loaded_asset(balance)
(root / "Saved/Validation").mkdir(parents=True, exist_ok=True)
(root / "Saved/Validation/mesh_import.json").write_text(json.dumps(report, indent=2), encoding="utf-8")
unreal.log(f"Model bindings ready: {len(report)} slots, including the user-provided corn patch expansion.")
