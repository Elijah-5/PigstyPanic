# Pigsty Panic VFX art

Five original built-in imagegen textures: ImpactBurst, SoftPuff, LeafPetal, HealingSigil, HoneyHex. Exact prompts are saved beside each PNG. Originals retain alpha and aspect ratio. UE imports use linear color, no mipmaps, max 512; sprite components preserve source aspect ratio.

Scripts/setup_frontend.py creates M_FX and M_Ring as parameterized, unlit, two-sided translucent materials with depth fade. Tint and Opacity are controlled by pooled runtime effects. Material graphs are authored in UE; imagegen supplies raster masks, not executable shaders.
