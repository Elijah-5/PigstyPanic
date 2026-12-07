"""Align the crown front with the hive entrance and the queen's flight direction."""
import unreal
lib = unreal.EditorAssetLibrary
balance = lib.load_asset('/Game/Pigsty/Data/DA_Balance')
balance.queen_accessory_rotation = unreal.Rotator(pitch=0, yaw=-90, roll=0)
records = list(balance.defenses)
next(x for x in records if x.kind == unreal.DefenseKind.BEEHIVE).accessory_rotation = unreal.Rotator(pitch=0, yaw=-90, roll=0)
balance.defenses = records
lib.save_loaded_asset(balance, False)
unreal.log('PIGSTY_ACCESSORIES_ALIGNED')
