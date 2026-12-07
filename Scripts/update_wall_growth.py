"""Update hay stages and pacing only; retain all supplied Meshy/animation bindings."""
from pathlib import Path
import json,unreal
root=Path(unreal.Paths.project_dir()).resolve();lib=unreal.EditorAssetLibrary
balance=lib.load_asset('/Game/Pigsty/Data/DA_Balance');fresh=unreal.get_default_object(unreal.PigstyBalance)
records=list(balance.defenses);hay=next(x for x in records if x.kind==unreal.DefenseKind.HAY_BARRICADE);default=next(x for x in fresh.defenses if x.kind==hay.kind)
# Compare stable numeric snapshots and asset paths; Python struct repr contains memory addresses.
def path(o):return o.get_path_name() if o else None
stats_fields=['damage','interval','range','health','radius','production','production_interval','slow','sting_dps','heal_cut','targets','ignore_armor','thorns','collection_range','self_repair','heal_fraction','mid_damage','edge_damage','vulnerability','effect_duration','vortex_interval','vortex_duration','nuclear_chance','nuclear_damage','nuclear_radius','nuclear_delay','taunt_duration','block_chance','reflect_chance','protection_range','guard_interval','repel_distance','repel_interval','briar_vulnerability','briar_duration','fatigue_max_stacks']
def snapshot_other():
 return {'towers':[{'kind':str(d.kind),'numbers':[d.cost,d.upgrade_cost,d.specialty_cost,d.evolution_a_cost,d.evolution_cost,d.ascension_a_cost,d.ascension_cost,d.max_health,d.upgraded_health,d.damage,d.fire_interval,d.range,d.production],'tiers':{p:{k:getattr(getattr(d,p),k) for k in stats_fields} for p in ['tier_two','branch_a','branch_b','tier_four_a','tier_four','tier_five_a','tier_five']},'art':{k:path(getattr(d,k)) for k in ['mesh','base_mesh','branch_a_accessory','branch_b_accessory','tier_four_accessory','tier_four_a_accessory']}} for d in balance.defenses if d.kind!=hay.kind],
 'enemies':[{'kind':str(e.kind),'numbers':[e.max_health,e.speed,e.attack_damage,e.attack_interval,e.corn_drop,e.armor,e.splash_multiplier],'art':{k:path(getattr(e,k)) for k in ['mesh','static_mesh','idle','walk','run','attack','block','block_alt','skill']}} for e in balance.invaders],
 'maps':[[[(p.x,p.y) for p in route.corners] for route in m.routes] for m in balance.maps]}
before=snapshot_other();art={p:path(getattr(hay,p)) for p in ['mesh','base_mesh','branch_a_accessory','branch_b_accessory']}
for p in ['max_health','upgraded_health','tier_two','branch_a','branch_b','tier_four_a','tier_four','tier_five_a','tier_five','evolution_a_cost','evolution_cost','ascension_a_cost','ascension_cost','evolution_unlock_level','ascension_unlock_level']:
    hay.set_editor_property(p,default.get_editor_property(p))
balance.defenses=records
previous=list(balance.levels);levels=list(fresh.levels);changed=[]
for li,(old,new) in enumerate(zip(previous,levels),1):
    # Import timestamps only into the current authored formations; preserve rank, roster, costs, map and title.
    assert len(old.waves)==len(new.waves),(li,'waves')
    waves=list(old.waves)
    for wi,(ow,nw) in enumerate(zip(waves,new.waves),1):
        old_spawns=list(ow.spawns);new_spawns=list(nw.spawns)
        key=lambda s:(s.squad,int(s.lane),str(s.kind),int(s.tier),int(s.after_boss_defeats),bool(s.boss_escort))
        # Sorting by occurrence within squad avoids cross-group time-order changes.
        bins={}
        for x in new_spawns:bins.setdefault(key(x),[]).append(x)
        first_old=min(x.at_time for x in old_spawns);last_old=max(x.at_time for x in old_spawns);changes=0
        for x in old_spawns:
            items=bins.get(key(x));assert items,(li,wi,key(x))
            y=items.pop(0)
            if abs(x.at_time-y.at_time)>.001:changes+=1
            x.at_time=y.at_time;x.delay=y.delay
        assert all(not v for v in bins.values())
        old_spawns.sort(key=lambda x:x.at_time);ow.spawns=old_spawns
        assert abs(first_old-min(x.at_time for x in old_spawns))<.001
        assert max(x.at_time for x in old_spawns)<=last_old+2.001
        if changes:changed.append({'level':li,'wave':wi,'shifted_units':changes,'last_spawn_extension':round(max(x.at_time for x in old_spawns)-last_old,3)})
    old.waves=waves;old.unlock_message=fresh.unlock_summary(li) if hasattr(fresh,'unlock_summary') else old.unlock_message
    levels[li-1]=old
balance.levels=levels;balance.waves=levels[0].waves
assert snapshot_other()==before,'Unrelated stats/art changed'
assert art=={p:path(getattr(hay,p)) for p in art},'Hay bindings changed'
lib.save_loaded_asset(balance,False)
pacing=[]
for li,level in enumerate(balance.levels):
 for wi,wave in enumerate(level.waves):
  if any(x.tier==5 for x in wave.spawns):continue
  limit=6 if li<6 else 8 if li<10 and wi<(len(level.waves)+1)//2 else 100000
  pause=2 if li<6 else 1.5
  for gi in range(len(wave.formations)):
   group=sorted((x for x in wave.spawns if x.squad==gi),key=lambda x:x.at_time)
   if len(group)>limit:
    actual=group[limit].at_time-group[limit-1].at_time
    assert abs(actual-(group[0].delay+pause))<.005
    pacing.append({'level':li+1,'wave':wi+1,'squad':gi,'break_after':limit,'extra_seconds':pause})
out={'hay_health':[hay.max_health,hay.tier_two.health,hay.branch_a.health,hay.branch_b.health,hay.tier_four_a.health,hay.tier_four.health,hay.tier_five_a.health,hay.tier_five.health],'stage_costs':[hay.cost,hay.upgrade_cost,hay.specialty_cost,hay.evolution_a_cost,hay.ascension_a_cost],'unlock_levels':[hay.evolution_unlock_level,hay.ascension_unlock_level],'unrelated_stats_and_art_preserved':True,'pacing_changes':changed,'pacing_rule_groups':pacing,'timing_note':'Assets that inherit constructor defaults already expose the new timing before import; pacing_rule_groups verifies actual loaded data.'}
(root/'Saved/Validation/wall_growth_import.json').write_text(json.dumps(out,indent=2)+'\n');unreal.log('PIGSTY_WALL_GROWTH_READY')
