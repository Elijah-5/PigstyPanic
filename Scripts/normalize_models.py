"""Normalize already-imported Meshy actors and verify actual transformed bounds in UE."""
import json
from pathlib import Path
import unreal

root = Path(unreal.Paths.project_dir()).resolve()
config = json.loads((root / "SourceArt/Incoming/bindings.json").read_text())
imports = json.loads((root / "Saved/Validation/mesh_import.json").read_text())
library = unreal.EditorAssetLibrary
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
balance = library.load_asset("/Game/Pigsty/Data/DA_Balance")
records = list(balance.invaders)
defenses = list(balance.defenses)
mapping = {"02_farmhand": unreal.InvaderKind.FARMHAND, "03_runner": unreal.InvaderKind.RUNNER,
           "04_heavy": unreal.InvaderKind.HEAVY, "05_captain": unreal.InvaderKind.CAPTAIN}
report = []
for imported in imports:
    slot = imported["slot"]
    entry = config["models"][slot]
    mesh = library.load_asset(imported["mesh"])
    skeletal = isinstance(mesh, unreal.SkeletalMesh)
    record = next((record for record in records if record.kind == mapping[slot]), None) if slot in mapping else None
    if slot in {"07_corn_launcher", "08_pumpkin_mortar"}:
        kind = unreal.DefenseKind.CORN_LAUNCHER if slot == "07_corn_launcher" else unreal.DefenseKind.PUMPKIN_MORTAR
        record = next(record for record in defenses if record.kind == kind)
    old_rotation = str(record.mesh_rotation if record else balance.pig_mesh_rotation if slot == "01_pig" else "static")
    rotation = unreal.Rotator(pitch=0, yaw=float(entry.get("yaw", -90)), roll=0)
    actor = actors.spawn_actor_from_class(unreal.SkeletalMeshActor if skeletal else unreal.StaticMeshActor, unreal.Vector(0, 0, 0))
    component = actor.skeletal_mesh_component if skeletal else actor.static_mesh_component
    if skeletal:
        component.set_skeletal_mesh(mesh);component.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION);component.set_editor_property("component_use_fixed_skel_bounds",True)
    else: component.set_static_mesh(mesh)
    component.set_relative_rotation(rotation, False, True)
    origin, extent = actor.get_actor_bounds(False)
    scale_value = float(entry["height_cm"]) / (2 * extent.z)
    scale = unreal.Vector(scale_value, scale_value, scale_value)
    offset = unreal.Vector(0, 0, -(origin.z - extent.z) * scale_value)
    component.set_relative_scale3d(scale)
    component.set_relative_location(offset, False, True)
    final_origin, final_extent = actor.get_actor_bounds(False)
    actors.destroy_actor(actor)
    height = 2 * final_extent.z
    minimum = final_origin.z - final_extent.z
    if abs(height - float(entry["height_cm"])) > 1 or abs(minimum) > 1:
        raise RuntimeError(f"{slot}: invalid normalized bounds {height}, floor {minimum}")
    if record:
        record.mesh_rotation = rotation; record.mesh_scale = scale; record.mesh_offset = offset
    elif slot == "01_pig":
        balance.set_editor_property("pig_mesh_rotation", rotation)
        balance.set_editor_property("pig_mesh_scale", scale); balance.set_editor_property("pig_mesh_offset", offset)
    elif slot == "06_pigsty":
        balance.set_editor_property("sty_mesh_scale", scale); balance.set_editor_property("sty_mesh_offset", offset)
    report.append({"slot": slot, "old_rotation": old_rotation, "new_rotation": str(rotation),
                   "height_cm": height, "floor_z": minimum, "scale": scale_value})
    unreal.log(f"PIGSTY_NORMALIZED {slot} old={old_rotation} new={rotation} height={height:.2f} floor={minimum:.2f}")
balance.set_editor_property("invaders", records)
balance.set_editor_property("defenses", defenses)
library.save_loaded_asset(balance)
(root / "Saved/Validation/model_transforms.json").write_text(json.dumps(report, indent=2))
