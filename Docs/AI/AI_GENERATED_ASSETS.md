# Pigsty Panic — AI-Generated and AI-Assisted Assets

Coding AI: **Codex**. Image generation: **OpenAI built-in imagegen**. Model and texture generation: **Meshy**, operated by the author using AI reference images, low-poly generation, and texture generation.

Links below point to files included in this repository. Unreal `.uasset` files can be opened in Unreal Engine; GitHub does not preview their contents.

| Asset category | Tool | Assets | Repository location |
|---|---|---|---|
| 3D models and textures | Meshy | 22 model designs covering characters, defenses, buildings, and accessories | Imported [models](../../Content/Pigsty/Models/), [accessories](../../Content/Pigsty/Accessories/), and [source records](../../SourceArt/Incoming/); individual locations below |
| UI images | OpenAI imagegen | 28 source images, including one superseded atlas; 27 corresponding runtime imports | [PNG images and prompts](../../SourceArt/UI/); [UE imports](../../Content/Pigsty/UI/) |
| Effect textures | OpenAI imagegen | 12 textures for healing, impacts, portals, blessings, fractures, and evolution effects | [Images and prompts](../../SourceArt/FX/); [UE effects](../../Content/Pigsty/FX/); [evolution assets](../../Content/Pigsty/Evolution/) |
| Concept artwork | OpenAI imagegen | 73 character, building, accessory, and upgrade references, including alternatives | **Prompts and provenance only:** [model references](../../SourceArt/Meshy/), [accessory references](../../SourceArt/Accessories/), and [upgrade concepts](../../SourceArt/Concepts/). Original concept PNGs are local-only. |
| Texture correction | OpenAI imagegen + Codex | Localized saboteur skin-color repair | [Prompt and provenance](../../SourceArt/Derived/18_saboteur/); [imported model and textures](../../Content/Pigsty/Models/18_saboteur/). The repair-source PNG is local-only. |
| Procedural geometry | Codex-authored scripts | 14 designs, including shields, pumpkin parts, a queen stinger, projectiles, and evolution decorations | [Editable OBJ sources](../../SourceArt/Handcrafted/), [additional OBJ sources](../../SourceArt/Derived/), and [generation scripts](../../Scripts/); UE copies in [accessories](../../Content/Pigsty/Accessories/), [effects](../../Content/Pigsty/FX/), and [evolution](../../Content/Pigsty/Evolution/) |
| Vector icons | Codex | Three symbol sheets with native Slate implementations | [Compact interface](../../SourceArt/UI/CompactInterfaceSymbols.svg), [wall abilities](../../SourceArt/UI/WallAbilities.svg), and [ordnance abilities](../../SourceArt/UI/OrdnanceAbilities.svg) |
| Rendered portrait | Codex + Blender | Saboteur portrait rendered from the supplied model | [Portrait PNG](../../SourceArt/UI/Saboteur.png), [render provenance](../../SourceArt/UI/Saboteur.render.json), and [render script](../../Scripts/create_saboteur_presentation_blender.py) |
| Audio | Codex-authored Python | 30 sample-free synthesized music, ambience, and sound-effect files | [Source WAVs](../../SourceArt/Audio/); [UE audio](../../Content/Pigsty/Audio/); [base synthesis](../../Scripts/synthesize_audio.py), [combat synthesis](../../Scripts/synthesize_combat_audio.py), [queen cue](../../Scripts/synthesize_queen_finisher.py), and [ordnance audio](../../Scripts/create_ordnance_art.py) |
| Code and materials | Codex | Gameplay, UI, animation integration, saves, effects, materials, build tools, tests, and balance analysis | [Gameplay source](../../Plugins/PigstyGameplay/Source/PigstyGameplay/), [project targets](../../Source/), [tools](../../Scripts/), [materials](../../Content/Pigsty/Materials/), [effect materials](../../Content/Pigsty/FX/), and [evolution materials](../../Content/Pigsty/Evolution/) |

## Individual Meshy Model Locations

Each entry covers a generated model design and its associated texture set. Derived components are not counted as additional Meshy designs.

| Model design | Imported repository location |
|---|---|
| Daisy the pig | [01_pig](../../Content/Pigsty/Models/01_pig/) |
| Farmhand | [02_farmhand](../../Content/Pigsty/Models/02_farmhand/) |
| Runner | [03_runner](../../Content/Pigsty/Models/03_runner/) |
| Heavy blacksmith | [04_heavy](../../Content/Pigsty/Models/04_heavy/) |
| Captain | [05_captain](../../Content/Pigsty/Models/05_captain/) |
| Pigsty | [06_pigsty](../../Content/Pigsty/Models/06_pigsty/) |
| Corn launcher | [07_corn_launcher](../../Content/Pigsty/Models/07_corn_launcher/) |
| Pumpkin mortar | [08_pumpkin_mortar](../../Content/Pigsty/Models/08_pumpkin_mortar/) |
| Corn patch | [09_corn_patch](../../Content/Pigsty/Models/09_corn_patch/) |
| Priest | [10_priest](../../Content/Pigsty/Models/10_priest/) |
| Slinger | [11_slinger](../../Content/Pigsty/Models/11_slinger/) |
| Mud sprinkler | [12_mud_sprinkler](../../Content/Pigsty/Models/12_mud_sprinkler/) |
| Beehive | [13_beehive](../../Content/Pigsty/Models/13_beehive/) |
| Bee | [14_bee](../../Content/Pigsty/Models/14_bee/) |
| Honeywing Crown | [BeeCrown](../../Content/Pigsty/Accessories/BeeCrown/) |
| Lotus Alchemy Crown | [LotusHealing](../../Content/Pigsty/Accessories/LotusHealing/) |
| Nuclear pumpkin | [NuclearPumpkin](../../Content/Pigsty/Accessories/NuclearPumpkin/) |
| Fire-can saboteur | [18_saboteur](../../Content/Pigsty/Models/18_saboteur/) |
| Tin scarecrow | [19_tin_scarecrow](../../Content/Pigsty/Models/19_tin_scarecrow/) |
| Leaf focus collar | [LeafFocus.uasset](../../Content/Pigsty/Accessories/MeshyKit/LeafFocus.uasset) |
| Repeated corn barrel | [RepeatBarrel.uasset](../../Content/Pigsty/Accessories/MeshyKit/RepeatBarrel.uasset) |
| Briar harrow rail | [BriarRail.uasset](../../Content/Pigsty/Accessories/MeshyKit/BriarRail.uasset) |

## Attribution and Availability

The image counts describe source files: 73 concepts, 28 UI images, 12 effect textures, and one texture-repair source total **114 imagegen images**. Historical alternatives are included; atlas cells are not counted separately. These totals were checked against the local project, including original images excluded from Git.

Large Blender/FBX originals, model source textures, concept PNGs, and the saboteur repair-source PNG are excluded by [.gitignore](../../.gitignore). The imported runtime assets, available lightweight sources, prompts, and provenance records are included. Reimporting a model requires its corresponding local original files.

Supplied Meshy/Mixamo-labelled motion clips were integrated with Codex assistance. Their original motions are not claimed as LLM-generated. Unreal Engine code, shapes, fonts, and engine resources are excluded from the AI-generated asset count. The existing ledger records no external CC0 model use.

Further records: [asset ledger](../ASSETS.md), [development log](DEVELOPMENT_LOG.md), and [earlier machine-readable asset snapshot](../../SourceArt/assets.json). The earlier snapshot does not include every later addition.
