Pigsty Panic — Lotus healing attachment reuse

The existing LotusHealing_Low mesh (1800 triangles) is now used by IV/V healing hives.
The original mesh, UVs, texture and DA_Balance are not reimported or modified.
The existing extracted HealingBottle still supplies the thrown healing projectile.

Visual channels on ONE mesh / ONE dynamic material:
- HealingCharges 0..3: pale grey transparent empty glass versus solid mint-green medicine.
- NectarCharges 0..2 (IV), 0..3 (V): dark grey-brown inactive lotus versus warm gold pulsing lotus.
- Counts update independently; no per-frame material allocation or per-bottle meshes.
- Temporal masked transparency keeps solid surfaces correctly depth-tested on the joined mesh.
- Wooden braces and pipes retain the original texture; no point lights were added.
- Attachment is low at the front of the hive. Bottle flight origins follow the real lid positions.

Basic native checks only: charge combinations, real upgrade interfaces, healing consumption,
pause, contact healing, refund, native Metal rendering and shared FX pool limit.
No full campaign/opening/wave balance test was performed or balance values changed.

Native screenshot fixtures are diagnostic (8200 test corn), not normal play:
hive-charges.png: left 0 healing / 0 nectar; centre 1 healing / 2 nectar; right 3 / 3.
hive-detail.png: right hive after one healing delivery, 2 healing / 3 nectar.

Art delivery: SourceArt/Concepts/UpgradeKit-v1/index.html
5 coherent tower-family sheets + 6 new standalone accessories for Meshy.
Existing Honeywing Crown and Lotus Alchemy Crown are reused, not new model requests.
Triangle counts in the art manifest are simplification targets, not completed meshes.
