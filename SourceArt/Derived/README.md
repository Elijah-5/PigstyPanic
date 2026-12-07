# Editable low-poly model derivatives

Generated from the user's existing Meshy FBXs with Blender 4.5.3. Original source meshes and texture maps remain in `SourceArt/Incoming`. The high-poly segmentation reference is outside `Content` and is never cooked into the game.

- `09_corn_patch/CornCob.fbx`: extracted, centered reusable corn cob. Runtime pickup height is 32 cm.
- `09_corn_patch/Soil.fbx`, `Crops.fbx`: a shared-origin split for harvest movement.
- `07_corn_launcher` and `08_pumpkin_mortar`: `Base.fbx`, `Barrel.fbx`, and editable Blender scenes. Shared origins preserve assembly alignment; UE stores the pivot separately.
- `02_farmhand` through `05_captain`, plus `10_priest` and `11_slinger`: original low-poly topology with a common 14-bone layout and three procedural animation templates. Each folder contains mesh, three clips and an editable rig scene.

To regenerate, run Blender 4.5 with `--background --factory-startup --python Scripts/derive_models_blender.py` from the project, then `python3 Scripts/stage_derivatives.py`. Rebuild the plugin first if interfaces changed; import humanoid slots through `editor_task.py Scripts/import_meshy.py --slots 02_farmhand 03_runner 04_heavy 05_captain`, then import parts through `editor_task.py Scripts/import_parts.py`. The importer explicitly saves skeleton dependencies and enables skeletal material usage.

These are simple game animations with spatial skin weights, without foot IK or cloth simulation. They should be reviewed in UE when changing proportions, clothing or animation amplitude. Parts and clips reuse source model textures and do not consume new Meshy model generations.

`12_mud_sprinkler` and `13_beehive` contain the support tower bases and moving heads. `14_bee` contains Body, WingLeft and WingRight with shared origins. `derive_extra_models_blender.py` identifies the blue wing regions from the original UV atlas and exports independent pieces; UE stores wing-root pivots separately. All supplied meshes remain low poly.


## 用户动作重定向

Scripts/retarget_mixamo_blender.py 将用户提供的 Walking、Running、Attack、Block8、Block10 重定向到六个原 14 骨骼，移除水平根位移并保留目标肢体长度与 UV。当前五段动作各六份，Stand and Chat 为待机，共 36 个运行片段。EditableWalk/Run/Attack/Block/BlockAlt.blend 可编辑；ProceduralWalk/Attack.fbx 与原 EditableRig.blend 保留旧版。专用 import_mixamo.py 导入并绑定，原动画不通过模型重导入流程覆盖。人物图鉴默认 Stand and Chat。


The current six retargeted actions per humanoid use a stable lateral pole for leg roll, continuous quaternion signs and linear animation keys. This corrects the running foot's near-180-degree shortest-arc ambiguity. The pre-fix 36 FBX clips are retained under Saved/Backups/pre_repair_animation/Animations. Source FBX inputs are read from SourceArt/AnimationSource, so recreating clips no longer requires the Downloads folders to remain present.


Current runtime binding (supersedes the 14-bone notes above): MeshyHumanoid.fbx and EditableMeshyRig.blend contain the supplied complete 72-bone hierarchy. The farmhand retains the exact supplied animated surface and skin; five other original low-poly meshes retain their topology and UV and receive barycentric transfers from the registered supplied skin. MeshyActions contains six full-amplitude actions per character. No limb-angle gain, stride reduction or joint clamp is applied. Only net horizontal clip drift is removed; cyclic hip sway is retained. Build with build_meshy_bindings_blender.py, then bake_meshy_full_actions_blender.py; import with import_meshy_full_bindings.py. Earlier files are historical, not the active rig.

UE export retains a non-deforming PigstyMeshyRig container root so UE 5.2 does not strip Blender Armature unit scaling. The 72 supplied bones stay unchanged; the UE hierarchy contains 73 nodes including that container.
