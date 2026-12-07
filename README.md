# Pigsty Panic

A single-player 3D farm tower defense game built with **Unreal Engine 5.2.1**, developed primarily for **macOS Apple Silicon**. Control a pig, collect corn, construct defenses, and protect the pigsty from waves of human invaders. The game includes branching upgrades, boss abilities, separate save slots, and live combat statistics.

## Build and Run

Install Unreal Engine 5.2, Xcode, and Python 3. The tools expect the engine at `/Users/Shared/Epic Games/UE_5.2`; set `UE_ROOT` to use another installation path.

```sh
git clone https://github.com/Elijah-5/PigstyPanic.git
cd PigstyPanic
python3 Scripts/build_macos.py
python3 Scripts/play.py
```

You can also open `PigstyPanic.uproject` and use Play in the editor. Allow Unreal to compile project modules when prompted. The default map is `/Game/Maps/Farm`; the farm and gameplay objects are created at runtime.

```sh
# Package a local Mac application
python3 Scripts/package_macos.py
# Run targeted rules and queue checks
python3 Scripts/validate_project.py frontend-rules queue
```

The packaging script writes `Build/Mac/PigstyPanic.app`. Packaged applications and build outputs are excluded from Git. Build compatibility helpers are in [Scripts/ue_tools.py](Scripts/ue_tools.py).

## Controls

| Action | Input |
|---|---|
| Move | WASD / arrow keys |
| Zoom | Mouse wheel |
| Select a defense | 1–7 |
| Place / cancel construction | Left / right mouse button |
| Select a built defense | Left-click outside construction mode |
| Upgrade | E or the upgrade button |
| Start the next wave | Space |
| Enter / leave inspection | F with a selected object |
| Toggle combat statistics | Tab |
| Pause / resume | Esc |

Place hay barricades on the road and other defenses off the road. Walk near dropped corn to collect it. Construction and upgrades require proximity; details panels and catalogs show the current mechanics and values.

## AI-Generated and AI-Assisted Assets

Coding AI: **Codex**. Images: **OpenAI built-in imagegen**. Models and textures: **Meshy**, operated by the author using AI reference images and low-poly/texture-generation features.

| Asset category | Tool | Repository location |
|---|---|---|
| 22 model designs and texture sets | Meshy | Imported [models](Content/Pigsty/Models/), [accessories](Content/Pigsty/Accessories/), and [source records](SourceArt/Incoming/) |
| 28 UI source images, including one superseded atlas | OpenAI imagegen | [Images and prompts](SourceArt/UI/); [UE imports](Content/Pigsty/UI/) |
| 12 effect textures | OpenAI imagegen | [Images and prompts](SourceArt/FX/); [UE effects](Content/Pigsty/FX/); [evolution assets](Content/Pigsty/Evolution/) |
| 73 concept/reference images | OpenAI imagegen | **Prompts and provenance only:** [model references](SourceArt/Meshy/), [accessory references](SourceArt/Accessories/), and [upgrade concepts](SourceArt/Concepts/). Original PNGs are local-only. |
| Saboteur texture correction | OpenAI imagegen + Codex | [Prompt and provenance](SourceArt/Derived/18_saboteur/); [imported textures](Content/Pigsty/Models/18_saboteur/). Repair-source PNG is local-only. |
| 14 procedural geometry designs | Codex-authored scripts | [OBJ sources](SourceArt/Handcrafted/), [additional sources](SourceArt/Derived/), and [generation scripts](Scripts/); imported in [accessories](Content/Pigsty/Accessories/), [effects](Content/Pigsty/FX/), and [evolution](Content/Pigsty/Evolution/) |
| Three vector symbol sheets and a rendered portrait | Codex + Blender | [SVG sheets, portrait, and source records](SourceArt/UI/) |
| 30 procedurally synthesized audio files | Codex-authored Python | [Source WAVs](SourceArt/Audio/); [UE audio](Content/Pigsty/Audio/); [synthesis script](Scripts/synthesize_audio.py) |
| Code, materials, and analysis tools | Codex | [Gameplay source](Plugins/PigstyGameplay/Source/PigstyGameplay/), [project targets](Source/), [scripts](Scripts/), and [materials](Content/Pigsty/Materials/) |

See the [AI asset index](Docs/AI/AI_GENERATED_ASSETS.md) for individual model locations, additional scripts, and attribution. Counts include labelled historical source versions; they do not represent generation attempts or atlas cells.

Supplied Meshy/Mixamo-labelled animation exports were integrated with Codex assistance; their original motions are not claimed as LLM-generated. Audio was synthesized without external samples. Engine shapes, fonts, and engine resources retain their own provenance. Meshy exports are not labelled CC0.

## Repository Layout

| Directory | Contents |
|---|---|
| [Content/](Content/) | Imported UE maps, models, animations, materials, UI, audio, balance assets, and save seed |
| [Plugins/PigstyGameplay/Source/](Plugins/PigstyGameplay/Source/) | Gameplay, interface, effects, and native validation scenarios |
| [Source/](Source/) and [Config/](Config/) | Build targets, engine settings, balance configuration, and route history |
| [Scripts/](Scripts/) | Build, packaging, validation, analysis, and asset-processing tools |
| [SourceArt/](SourceArt/) | Lightweight data, prompts, provenance, procedural geometry, and retained UI/effect/audio sources |
| [Docs/](Docs/) | Architecture, gameplay, asset records, development history, and analysis reports |

The repository includes the imported assets needed to build and run the game. Large Blender/FBX originals, model source textures, concept images, preview captures, raw audit traces, caches, backups, and raw chat exports remain local and are excluded by [.gitignore](.gitignore). Reimporting original models or running tools that require those files needs the corresponding local source library. Some historical report links also require these local files.

## Documentation

- [Architecture](Docs/ARCHITECTURE.md) and [campaign history](Docs/CAMPAIGN.md)
- [AI asset index](Docs/AI/AI_GENERATED_ASSETS.md), [asset ledger](Docs/ASSETS.md), and [development log](Docs/AI/DEVELOPMENT_LOG.md)
- [Combat statistics](Docs/COMBAT_STATISTICS.md) and [balance tools](Docs/BALANCE_TOOL.md)
- [Validation records](Docs/Validation/README.md) and [workspace organization](Docs/Workspace/README.md)

Historical validation applies to its recorded revision. It does not establish that the current game has been fully retested across every level, resolution, or long-session performance case.
