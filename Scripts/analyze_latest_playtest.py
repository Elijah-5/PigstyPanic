#!/usr/bin/env python3
"""Read-only review of a completed local run; distinguishes play contribution from strength."""
import argparse,bisect,collections,csv,hashlib,json,math,statistics
from pathlib import Path
from strength_framework import dashboard,csv_file
from playtest_context import map_context, outcome
ROOT=Path(__file__).resolve().parents[1]
NAMES=['玉米田','玉米炮','干草墙','迫击炮','泥浆塔','蜂巢','稻草人']
BRANCH={0:{1:'治疗田',2:'收集田'},1:{1:'穿甲/聚能',2:'连射'},2:{1:'加固',2:'荆棘'},3:{1:'重弹/核弹',2:'散射/集束'},4:{1:'深泥',2:'广域'},5:{1:'治疗蜂群',2:'蜂后'},6:{1:'庇护',2:'反弹'}}
def name(k,t,b):return (BRANCH[k].get(b,NAMES[k]) if t>=3 else NAMES[k])+f' {t}级'
def categories(t):return [t.get('attributed_life',0),t.get('shield',0),t.get('mechanic',0),t.get('amplification_estimate',0)+t.get('healing_prevented',0),t.get('healing_effective',0),t.get('burn_prevented',0)+max(0,t.get('tanked',0)-t.get('guard_cost',0))+max(0,t.get('blocked',0)-t.get('guard_cost',0)),t.get('control_seconds',0),t.get('corn_produced',0)]
def review(path,out):
    d=json.loads(path.read_text());assert not d['diagnostic'];context=map_context(d)
    towers={x['id']:x for x in d['towers']};hist=collections.defaultdict(list)
    for e in d['stages']:hist[e['source']].append(e)
    def state(s,t):
        a=hist[s];i=bisect.bisect_right([x['time'] for x in a],t)-1;return a[max(0,i)]
    deaths={};damage=collections.defaultdict(lambda:collections.defaultdict(float));bywave=collections.defaultdict(lambda:collections.defaultdict(float));heals=collections.defaultdict(float);produced=collections.defaultdict(float);nectar=[];cleanses=collections.Counter();douses=collections.Counter();boss=collections.defaultdict(lambda:dict(first=1e20,last=0,life=0,shield=0,mechanic=0,hits=0));enemyrows=collections.defaultdict(lambda:dict(first=1e20,last=0,life=0,shield=0,mechanic=0,tier=0,kind=0));pending={};eventtypes=collections.Counter();rawdamage=0;buildactors={}
    with (path.parent/'events.jsonl').open() as f:
        for line in f:
            if not line.strip():continue
            e=json.loads(line);typ=e['type'].casefold();eventtypes[typ]+=1;s=e.get('source',0)
            if typ=='destroyed':deaths[s]=e['battle_time']
            if typ=='build':buildactors[e['target']]=s
            if typ=='damage':
                rawdamage+=1;key=(s,e['source_tier'],e['source_branch']);r=damage[key]
                for metric in ['life','shield','mechanic','overkill','requested']:r[metric]+=e.get(metric,0)
                r['hits']+=1;r['criticals']+=e.get('critical',False);r['periodic_life']+=e['life'] if e['periodic'] else 0
                wr=bywave[s,e['wave']]
                for metric in ['life','shield','mechanic']:wr[metric]+=e.get(metric,0)
                wr['hits']+=1
                er=enemyrows[e['target_instance']];er['kind']=e['enemy_kind'];er['tier']=e['enemy_tier'];er['first']=min(er['first'],e['battle_time']);er['last']=max(er['last'],e['battle_time'])
                for metric in ['life','shield','mechanic']:er[metric]+=e.get(metric,0)
                if e['enemy_tier']==5:
                    br=boss[e['enemy_kind'],e['target_instance']];br['first']=min(br['first'],e['battle_time']);br['last']=max(br['last'],e['battle_time']);br['hits']+=1
                    for metric in ['life','shield','mechanic']:br[metric]+=e.get(metric,0)
            elif typ=='poison_mechanic' and s in hist:
                st=state(s,e['time']);key=(s,st['tier'],st['branch']);damage[key]['mechanic']+=e['amount'];bywave[s,e['wave']]['mechanic']+=e['amount']
                if e.get('enemy_tier')==5:boss[e['enemy_kind'],e['target']]['mechanic']+=e['amount']
            elif typ in ['heal','production','nectar','cleanse','douse'] and s in hist:
                st=state(s,e['time']);key=(s,st['tier'],st['branch'])
                if typ=='heal':
                    heals[key]+=e.get('actual',e.get('amount',0));pk=(s,e.get('target'))
                    if pk in pending and abs(e['time']-pending[pk]['time'])<1e-5:
                        pending[pk]['effective_instant']=e['amount'];pending.pop(pk)
                if typ=='production':produced[key]+=e['amount']
                if typ=='nectar':
                    n=dict(e,source_tier=st['tier'],effective_instant=None,patient_source=buildactors.get(e.get('target')));nectar.append(n);pending[s,e.get('target')]=n
                if typ=='cleanse':cleanses[key]+=1
                if typ=='douse':douses[key]+=1
    assert rawdamage==d['damage_events'],'Detailed damage events incomplete'
    exposure=collections.defaultdict(float);cornseconds=collections.defaultdict(float)
    for s,events in hist.items():
        end=deaths.get(s,d['battle_seconds'])
        for i,e in enumerate(events):
            last=min(end,events[i+1]['battle_time'] if i+1<len(events) else end);sec=max(0,last-e['battle_time']);key=(s,e['tier'],e['branch']);exposure[key]+=sec;cornseconds[key]+=sec*e['invested']
    # Only one amplification source in this run: distribute its cumulative one-second
    # samples by the provider's current stage, with the approximation explicit.
    amp_sources=[s for s,t in towers.items() if t['totals'].get('amplification_estimate',0)>0];amp=collections.defaultdict(float)
    if len(amp_sources)==1:
        prev=0;s=amp_sources[0]
        for e in d['timeline']:
            cur=e['totals'].get('amplification_estimate',0);delta=max(0,cur-prev);prev=cur
            if delta:st=state(s,e['time']);amp[s,st['tier'],st['branch']]+=delta
    weights=[40,5,5,15,15,10,5,5];team=categories(d['totals']);available=sum(w for w,v in zip(weights,team) if v>1e-5)
    tower_rows=[]
    for s,t in towers.items():
        v=t['totals'];cat=categories(v);parts=[100*w*x/y/available if y>1e-5 else 0 for w,x,y in zip(weights,cat,team)];seconds=sum(v for k,v in exposure.items() if k[0]==s);cs=sum(v for k,v in cornseconds.items() if k[0]==s)
        tower_rows.append(dict(source=s,name=name(t['kind'],t['tier'],t['branch']),kind=t['kind'],final_tier=t['tier'],final_branch=t['branch'],invested=t['invested'],alive=t['alive'],active_seconds=seconds,life=v['life'],shield=v['shield'],damage=v['life']+v['shield'],mechanic=v['mechanic'],attributed_life=v['attributed_life'],amp_estimate=v['amplification_estimate'],healing_effective=v['healing_effective'],healing_requested=v['healing_requested'],heal_efficiency=v['healing_effective']/v['healing_requested'] if v['healing_requested'] else None,heal_prevented=v['healing_prevented'],control_seconds=v['control_seconds'],corn_produced=v['corn_produced'],tanked=v['tanked'],output_points=sum(parts[:3]),support_points=sum(parts[3:]),contribution_points=sum(parts),damage_per_active_second=(v['life']+v['shield'])/seconds if seconds else None,damage_per_100_corn_seconds=(v['life']+v['shield'])/cs*100 if cs else None))
    tower_rows.sort(key=lambda x:x['contribution_points'],reverse=True)
    stage_rows=[]
    for key,sec in exposure.items():
        s,t,b=key;v=damage[key];amount=v['life']+v['shield'];cost=next(e['invested'] for e in hist[s] if e['tier']==t and e['branch']==b)
        stage_rows.append(dict(source=s,name=name(towers[s]['kind'],t,b),kind=towers[s]['kind'],tier=t,branch=b,invested=cost,active_seconds=sec,life=v['life'],shield=v['shield'],damage=amount,mechanic_event_only=v['mechanic'],dps=amount/sec if sec else None,damage_per100=amount/sec/cost*100 if sec else None,overkill=v['overkill'],overkill_fraction=v['overkill']/(amount+v['overkill']) if amount+v['overkill'] else None,healing_effective_by_current_stage=heals[key],amp_estimate_from_1s_samples=amp[key] if len(amp_sources)==1 else None,corn_produced=produced[key],nectar_triggers=sum(n['source']==s and n['source_tier']==t for n in nectar),nectar_effective_instant=sum(n['effective_instant'] or 0 for n in nectar if n['source']==s and n['source_tier']==t),cleanses=cleanses[key],douses=douses[key],short_exposure=sec<20))
    stage_rows.sort(key=lambda x:(x['kind'],x['source'],x['tier']))
    waves=[];last_hp=400;elapsed=0
    for w in d['waves']:
        n=w['wave'];a=[x for x in d['timeline'] if x['wave']==n and x['phase']=='EPigstyPhase::WaveActive'];pressure=[x['pressure'] for x in a];v=w['totals'];near=[x['near_sty_threat'] for x in a]
        waves.append(dict(wave=n,duration=w['duration'],battle_start=elapsed,battle_end=elapsed+w['duration'],sty_loss=last_hp-w['sty_health'],sty_end=w['sty_health'],damage=v['life']+v['shield'],mechanic=v['mechanic'],incoming_building_damage=v['tanked'],healing_effective=v['healing_effective'],amp_estimate=v['amplification_estimate'],corn_produced=v['corn_produced'],corn_end=w['corn'],corn_min=min([x['corn'] for x in a] or [w['corn']]),pressure_mean=statistics.mean(pressure) if a else 0,pressure_peak=max(pressure or [0]),near_sty_max=max(near or [0]),samples=len(a),destroyed_investment=sum(towers[s]['invested'] for s,t in deaths.items() if elapsed<=t<elapsed+w['duration'])))
        last_hp=w['sty_health'];elapsed+=w['duration']
    boss_rows=[dict(kind=k,instance=i,first_hit=v['first'],last_hit=v['last'],observed_hit_span=v['last']-v['first'],life=v['life'],shield=v['shield'],mechanic_event_only=v['mechanic']) for (k,i),v in boss.items()]
    target_rows=[]
    for (k,t) in sorted(set((e['kind'],e['tier']) for e in enemyrows.values())):
        a=[e for e in enemyrows.values() if e['kind']==k and e['tier']==t];target_rows.append(dict(kind=k,tier=t,observed_targets=len(a),life=sum(e['life'] for e in a),shield=sum(e['shield'] for e in a),median_hit_span=statistics.median(e['last']-e['first'] for e in a)))
    initial=[e for e in d['stages'] if e['battle_time']<=90];spend=0;eco=0;previous={}
    for e in initial:
        delta=e['invested']-previous.get(e['source'],0);previous[e['source']]=e['invested'];spend+=delta;eco+=delta if e['kind']==0 else 0
    summary=dict(end_reason=outcome(d),map_revision=context['map_revision'],map_source=context['map_source'],map_hash=context['map_hash'],level=d['level'],version=d['balance_version'],won=d['timeline'][-1]['phase']=='EPigstyPhase::Won',battle_seconds=d['battle_seconds'],wall_seconds=d['timeline'][-1]['time'],sty_final=d['timeline'][-1]['sty_health'],damage_events=d['damage_events'],unknown_sources=d['unknown_damage_events'],corn_income=d['corn_income'],corn_spent=d['corn_spent'],corn_final=d['timeline'][-1]['corn'],farm_investment=sum(t['invested'] for t in towers.values() if t['kind']==0),corn_produced=d['totals']['corn_produced'],opening90_spend=spend,opening90_economy_spend=eco,opening90_economy_share=eco/max(1,spend),nectar_triggers=len(nectar),nectar_effective_instant=sum(n['effective_instant'] or 0 for n in nectar),nectar_unpaired=sum(n['effective_instant'] is None for n in nectar),damage_event_life=sum(v['life'] for v in damage.values()),damage_event_mechanic=sum(v['mechanic'] for v in damage.values()),mechanic_summary=d['totals']['mechanic'],damage_credit_conservation=d['totals']['attributed_life']+d['totals']['amplification_estimate']-d['totals']['life'])
    result=dict(schema='pigsty.playtest-review.v2',source=str(path),map_context=context,source_hashes={str(p):hashlib.sha256(p.read_bytes()).hexdigest() for p in [path,path.parent/'events.jsonl']},summary=summary,towers=tower_rows,stages=stage_rows,waves=waves,bosses=boss_rows,enemy_profiles=target_rows,nectar=nectar,tower_waves=[dict(source=s,wave=w,**v) for (s,w),v in bywave.items()],limitations=['Observed contributions from one playtest do not establish intrinsic strength or opening viability.','Source tier damage uses attack snapshots; healing uses current stage, and amplification stage allocation uses 1s samples.','Existing pressure is an acute failure proxy, not complete boss difficulty.','In-game contribution shares normalize each category; exclusive support providers can rank highly without proving excessive efficiency.','Event coverage depends on telemetry_revision; missing events are unknown, not zero. Hit spans are not true lifetimes.'])
    out.mkdir(parents=True,exist_ok=True);(out/'review.json').write_text(json.dumps(result,ensure_ascii=False,indent=2)+'\n')
    for title,rows in [('towers',tower_rows),('stages',stage_rows),('waves',waves),('bosses',boss_rows),('enemy_profiles',target_rows),('nectar',nectar)]:csv_file(out/(title+'.csv'),rows)
    dashboard(out,'最新试玩：输出、辅助与波次压力',{'各建筑贡献':tower_rows,'按实际等级拆分':stage_rows,'每波压力':waves,'首领受击窗口':boss_rows,'敌人档位':target_rows,'急救蜜浆':nectar},'只分析，不修改数值。排行贡献不等于固有强度；伤害已包含增伤，不重复相加。')
    print(json.dumps(dict(summary=summary,towers=tower_rows,stages=[r for r in stage_rows if r['kind'] not in [0,2] and r['active_seconds']>=20],waves=waves,bosses=boss_rows),ensure_ascii=False,indent=2))
    return result,d

def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--run',type=Path);p.add_argument('--output',type=Path,default=ROOT/'Docs/Validation/playtest-latest');a=p.parse_args()
    if not a.run:
        files=[]
        for root in [ROOT/'Saved/Playtests',Path.home()/'Library/Application Support/Epic/PigstyPanic/Saved/Playtests']:
            for f in root.rglob('run.json') if root.exists() else []:
                if not json.loads(f.read_text()).get('diagnostic',True):files.append(f)
        assert files,'No real playtest found';a.run=max(files,key=lambda f:f.stat().st_mtime)
    review(a.run,a.output)
if __name__=='__main__':main()
