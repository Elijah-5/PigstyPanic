Lotus healing material revision 2

Replaced the former all-over dither shader. No model was regenerated.
The original 1800 triangles / 870 vertices and UV0 are retained exactly in a
material-section derivative; the source mesh, FBX and texture are unchanged.

- Wooden frame, pipes and fittings: original opaque material.
- Three bottle bodies: single-sided genuine translucent glass, no mesh-pattern dither.
- Charged bodies: green medicine with a high visible fill line above the wood bands.
- Three lotus heads: opaque graphite grey when empty, amber gold with a small
  breathing glow when charged. Geometry/facets remain visible.
- Four shared materials; no per-hive dynamic materials, per-frame allocation,
  local lights or added particles.
- Healing and emergency nectar inventories remain independent.
- Material sections are ordered rear bottles before the front bottle.

Basic checks: exact positions/UV0 hash, native Metal rendering, all inventory
combinations, healing consumption/refund and pause. No campaign balance changes.

hive-charges.png: left empty (0 / 0), middle partial (1 / 2), right full (3 / 3).
hive-detail.png: after one normal healing delivery (2 / 3).
Diagnostic screenshots use an isolated profile and test currency.
