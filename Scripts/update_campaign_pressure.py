"""Apply only the authored campaign schedules, preserving stats, art and progress."""
from pathlib import Path
import csv,json,math
import unreal
root=Path(unreal.Paths.project_dir()).resolve();lib=unreal.EditorAssetLibrary
balance=lib.load_asset('/Game/Pigsty/Data/DA_Balance');fresh=unreal.get_default_object(unreal.PigstyBalance)
stats_fields=['damage','interval','range','health','radius','production','production_interval','slow','sting_dps','heal_cut','targets','ignore_armor','thorns','collection_range','self_repair','heal_fraction','mid_damage','edge_damage','vulnerability','effect_duration','vortex_interval','vortex_duration','nuclear_chance','nuclear_damage','nuclear_radius','nuclear_delay']
def path(obj):return obj.get_path_name() if obj else None
def invariants():
    return {'defenses':[{'kind':str(d.kind),'costs':[d.cost,d.upgrade_cost,d.specialty_cost,d.evolution_a_cost,d.evolution_cost],'unlocks':[d.unlock_level,d.specialty_unlock_level],'base':[d.damage,d.fire_interval,d.range,d.max_health,d.production],
        'tiers':{s:{k:getattr(getattr(d,s),k) for k in stats_fields} for s in ['tier_two','branch_a','branch_b','tier_four_a','tier_four']},
        'art':{k:path(getattr(d,k)) for k in ['mesh','base_mesh','branch_a_accessory','branch_b_accessory','tier_four_accessory','tier_four_a_accessory']}} for d in balance.defenses],
        'invaders':[{'kind':str(e.kind),'numbers':[e.max_health,e.speed,e.attack_damage,e.attack_interval,e.corn_drop,e.armor,e.splash_multiplier],'art':{k:path(getattr(e,k)) for k in ['mesh','static_mesh','idle','walk','run','attack','block','block_alt']}} for e in balance.invaders],
        'maps':[[[(p.x,p.y) for p in route.corners] for route in m.routes] for m in balance.maps],
        'economy':[balance.starting_corn,balance.wave_reward]}
before=invariants();previous=list(balance.levels);levels=list(fresh.levels)
for i,level in enumerate(levels):
    level.starting_corn=previous[i].starting_corn;level.sty_health=previous[i].sty_health
balance.levels=levels;balance.waves=levels[0].waves
assert invariants()==before,'Campaign import changed unrelated gameplay or art'
lib.save_loaded_asset(balance,False)
rows=[];summary=[]
for li,level in enumerate(balance.levels,1):
    for wi,wave in enumerate(level.waves,1):
        hp=dps=0
        for s in wave.spawns:
            e=next(e for e in balance.invaders if e.kind==s.kind);factor=1.6 if s.tier==3 else 1.3 if s.tier==2 else 1
            hp+=e.max_health*factor+(balance.guard_shield*(1.4 if s.tier==3 else 1.2 if s.tier==2 else 1) if s.kind==unreal.InvaderKind.HEAVY else 0)
            dps+=e.attack_damage*(1.3 if s.tier==3 else 1.15 if s.tier==2 else 1)/e.attack_interval
        end=max(s.at_time for s in wave.spawns)
        row={'level':li,'wave':wi,'title':str(wave.title),'recovery':wave.recovery,'main_gate':wave.main_lane+1,'units':len(wave.spawns),'formations':len(wave.formations),'hp_plus_shield':round(hp,1),'contact_threat':round(hp+12*dps,1),'last_spawn_seconds':round(end,2),'first_nominal_contact':round(min(f.arrival_time for f in wave.formations),2),'last_nominal_contact':round(max(f.arrival_time for f in wave.formations),2),'tactic':str(wave.tactic)}
        rows.append(row)
        summary.append({**row,'groups':[{'gate':f.lane+1,'role':str(f.label),'units':f.count,'start':round(f.start_time,2),'nominal_contact':round(f.arrival_time,2),'reference_progress_cm':round(f.reference_progress),'march_speed':round(f.march_speed,2)} for f in wave.formations]})
output=root/'Saved/Validation';output.mkdir(parents=True,exist_ok=True)
(output/'campaign_pressure_import.json').write_text(json.dumps({'levels':10,'waves':len(rows),'invariants_preserved':True,'rows':summary,'notes':'Nominal contact uses an unobstructed shared reference 20 m before the pigsty; actual queues, towers and slows can delay it.'},ensure_ascii=False,indent=2)+'\n')
with (output/'campaign_pressure.csv').open('w',newline='') as f:
    writer=csv.DictWriter(f,fieldnames=list(rows[0]));writer.writeheader();writer.writerows(rows)
unreal.log('PIGSTY_PRESSURE_CAMPAIGN_READY: 65 authored waves; all unrelated stats, art and maps preserved')
