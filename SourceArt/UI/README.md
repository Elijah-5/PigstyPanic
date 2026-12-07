# Pigsty Panic UI assets

Twenty transparent PNG icons and one opaque menu illustration generated with the built-in imagegen tool. Each exact prompt is stored in the sibling `.prompt.txt` file. No API/CLI fallback or external icon pack was used. Source PNGs retain their original RGBA pixels (1254 × 1254 for the initial set; 1280 × 1280 for the four campaign additions); UE imports use the UI texture group, UserInterface2D compression, no mipmaps, sRGB and a maximum size of 512 (128 for ShieldMini / StarMini, 2048 for FarmMenu).

| File | Use |
|---|---|
| Corn.png | Currency and prices |
| Patch.png | Corn patch build card |
| Launcher.png | Corn launcher build card |
| Hay.png | Hay barricade build card |
| Mortar.png | Pumpkin mortar build card |
| Harvest.png | Upcoming harvest forecast |
| Sty.png | Pigsty health and menu identity |
| Farmhand.png | Farmhand wave preview |
| Runner.png | Runner wave preview |
| Heavy.png | Heavy wave preview |
| Captain.png | Captain wave preview |
| Priest.png / Slinger.png | New enemy portraits |
| Mud.png / Hive.png | New defense build cards |

Runtime textures live in `/Game/Pigsty/UI`; `Scripts/import_ui.py` imports and validates the initial fifteen. The corresponding import report is archived with the gameplay checks. Simple action symbols, panels, selection markers and health-bar shapes are native Slate/UMG graphics. These assets consume no additional Meshy model slots.


Frontend additions: LevelMap, DefenseBook, CharacterBook (transparent icons) and FarmMenu (opaque illustration, max runtime 2048). Scripts/setup_frontend.py imports these four and the five FX textures; all use their authored aspect ratio. The initial fifteen remain imported by import_ui.py.

Minimal status symbols: ShieldMini.png and StarMini.png were generated individually with built-in imagegen. Their sibling prompt files are the exact prompts. Scripts/import_mini_icons.py imports them at a maximum of 128 pixels; runtime status icons preserve source aspect in 17 px slots. The home illustration now covers the screen at its original ratio, with navigation overlaid in the quiet right-hand area.

Growth status extension: StatusGrowthAtlas.png is a new transparent 3×3 atlas generated with built-in imagegen, matched to StatusCoreAtlas. It contains emergency nectar ready/empty, beam charge, fatigue, briar vulnerability, apiary haste, critical chance, critical damage and repel. Exact prompt, source provenance and square UV mapping are in the sibling .prompt.txt, .source.json and .uv.json files. Critical icons are reserved assets. This review does not import textures, alter numerical balance or replace the game app.

Preferred growth atlas: StatusGrowthAtlas-v2.png. Only fatigue was redesigned as a tired glove plus hourglass to distinguish attack fatigue from movement slow. Version 1 remains archived; V2 has sibling prompt, provenance and UV files. No numerical or app changes.
