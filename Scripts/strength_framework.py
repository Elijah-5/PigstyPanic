#!/usr/bin/env python3
"""Versioned native strength scoring, local playtest analysis and explicit balance proposals."""
import argparse
import csv
import html
import json
import math
from pathlib import Path
import statistics
import random

ROOT=Path(__file__).resolve().parents[1]
DEFAULT_PROFILE=ROOT/'Config/Balance/strength-v4.json'

def write_json(path,data):
    path.parent.mkdir(parents=True,exist_ok=True)
    path.write_text(json.dumps(data,ensure_ascii=False,indent=2,allow_nan=False)+'\n')

def csv_file(path,rows):
    if not rows:return
    fields=list(dict.fromkeys(k for r in rows for k in r))
    with path.open('w',newline='',encoding='utf-8-sig') as f:
        w=csv.DictWriter(f,fields);w.writeheader()
        for row in rows:w.writerow({k:json.dumps(v,ensure_ascii=False) if isinstance(v,(dict,list)) else v for k,v in row.items()})

def read_report(path):
    if path.is_dir():path=path/'report.json' if (path/'report.json').exists() else path/'report/report.json'
    data=json.loads(path.read_text());assert data['complete'],'Incomplete native snapshot'
    if 'cases' in data and 'strength_records' not in data:data['strength_records']=[r for r in data['cases'] if r['suite']=='strength']
    return data

def outcome(row,profile):
    budget=max(1,row['candidate_budget'])
    if profile.get('version',1)>=3:
        assert 'cash_available' in row and 'candidate_resale_value' in row,'V3 requires the actual cash/resale ledger'
        economy=max(0,(row['cash_available']+row['candidate_resale_value'])/budget)
    else:economy=max(0,(row['unspent']+row['corn_generated']-row['corn_reinvested'])/budget)
    if profile.get('version',1)>=4 and row.get('objective_health',1)<=0:economy=0
    w=profile['outcome_weights']
    return w['threat']*row.get('neutralized_fixed_horizon',row['neutralized'])+w['assets']*row['asset_retention']+w['economy']*economy

def score(report,profile):
    native=report.get('strength_records',[])
    if profile.get('version',1)>=2:
        assert native and all('/' in r['background'] and r.get('horizon_weight') and r.get('background_weight') for r in native), 'V2 requires four-background, weighted-horizon native records; do not reuse V1 scores'
    assert native,'Native paired strength suite required; DPS alone cannot score healing/control'
    if profile.get('version',1)>=4:
        specs=json.loads((ROOT/profile['enemy_health_file']).read_text());hp={r['index']:r['health'] for r in specs['enemies']}
        def health(k,t):
            t=min(t,4 if k in specs['elite_kinds'] else 3);return hp[k]*specs['tier_multipliers'][str(t)]
        adjusted=[]
        for raw in native:
            r=dict(raw);n=r['targets'];t=r['enemy_tier'];scene=r['profile'];h=r['requested_duration']
            def kind(i,initial):
                if scene=='fast':return 1
                if scene=='fire':return (6 if i<3 else 2) if initial else (6 if i%3==0 else 2)
                if scene=='holy':return (4 if i==0 else 2 if i==1 else 0) if initial else (4 if i%4==0 else 0)
                if scene=='armor':return (2 if i==0 else 3 if i==1 else 0) if initial else (2 if i%3==0 else 0)
                return 0
            initial=sum(health(kind(i,True),t) for i in range(n));packet=sum(health(kind(i,False),t) for i in range(n));arrivals=list(range(120 if scene=='economy' else 30,int(h),30));planned=initial+len(arrivals)*packet
            removed=max(0,r['life_damage']-r.get('enemy_healed',0));r['planned_threat_hp']=planned;r['net_enemy_hp_removed']=removed;r['neutralized_fixed_horizon']=min(1,removed/max(1,planned));adjusted.append(r)
        native=adjusted
    if profile.get('version',1)>=4 and profile.get('minimum_reference_tier',1)>=2:
        # Tier-two corn upgrades are already available when the first mortar/hive
        # unlocks. Reuse the measured equivalent preset, with its five-corn cash
        # difference, instead of comparing a 110-corn tower against one 60-corn gun.
        inventory={r['key']:r for r in report['inventory']};corn=inventory['1-2-0'];anchors={}
        for r in native:
            if r['study']=='1-2-0' and r['variant']=='candidate':anchors[r['background'],r['profile'],r['seed']]=r
        revised=[]
        for r in native:
            stage=inventory[r['study']]
            if stage['tier']==1 and r['variant']=='reference' and r['candidate_budget']>=corn['total_cost']:
                ref=anchors.get((r['background'],r['profile'],r['seed']))
                if ref and ref['enemy_tier']==r['enemy_tier'] and ref['background_tier']==r['background_tier']:
                    v=dict(ref);v.update(study=r['study'],variant='reference',candidate_budget=r['candidate_budget'],reference_origin='measured 1-2-0 candidate, same arena/rank/horizon/seed, cash adjusted');v['cash_available']+=r['candidate_budget']-corn['total_cost'];r=v
            revised.append(r)
        native=revised
    groups={}
    for r in native:groups.setdefault((r['study'],r['background'],r['profile']),{}).setdefault(r['variant'],[]).append(r)
    scenes=[]
    for (key,bg,scene),g in groups.items():
        assert all(k in g for k in ['baseline','reference','candidate']),('Missing pair',key,bg,scene)
        b=statistics.mean(outcome(r,profile) for r in g['baseline']);ref=statistics.mean(outcome(r,profile) for r in g['reference']);gain=ref-b
        values=[outcome(r,profile)-b for r in g['candidate']]
        valid=gain>profile['minimum_reference_gain']
        ratios=[100*v/gain for v in values] if valid else []
        mean=statistics.mean(ratios) if ratios else None;sd=statistics.stdev(ratios) if len(ratios)>1 else 0
        # Resample the same seed across baseline/reference/candidate to preserve pairing.
        paired=[]
        for c in g['candidate']:
            bs=next((x for x in g['baseline'] if x.get('seed',0)==c.get('seed',0)),g['baseline'][0] if len(g['baseline'])==1 else None)
            rs=next((x for x in g['reference'] if x.get('seed',0)==c.get('seed',0)),g['reference'][0] if len(g['reference'])==1 else None)
            if bs is not None and rs is not None:paired.append((outcome(bs,profile),outcome(rs,profile),outcome(c,profile)))
        low=high=mean;unstable=False
        if valid and len(paired)>1:
            rng=random.Random(20261206);boot=[]
            for _ in range(500):
                draw=[rng.choice(paired) for _ in paired];den=statistics.mean(r-b for b,r,c in draw)
                if den>profile['minimum_reference_gain']:boot.append(100*statistics.mean(c-b for b,r,c in draw)/den)
            unstable=len(boot)<450
            if boot:boot.sort();low=boot[int(.025*(len(boot)-1))];high=boot[int(.975*(len(boot)-1))]
        half=max(abs(mean-low),abs(high-mean)) if mean is not None and low is not None else None
        scenes.append({'key':key,'background':bg,'scenario':scene,'weight':profile['scenario_weights'][scene]*g['candidate'][0].get('background_weight',.5)*g['candidate'][0].get('horizon_weight',1),'valid':valid,'reason':'' if valid else 'Reference saturated or insufficient positive signal','baseline_outcome':b,'reference_outcome':ref,'candidate_outcome':b+statistics.mean(values),'reference_gain':gain,'baseline_duration':statistics.mean(r['duration'] for r in g['baseline']),'reference_duration':statistics.mean(r['duration'] for r in g['reference']),'candidate_duration':statistics.mean(r['duration'] for r in g['candidate']),'candidate_objective_survival':statistics.mean(float(r.get('objective_health',0)>0) for r in g['candidate']),'enemy_tier':g['candidate'][0].get('enemy_tier'),'score':mean,'sd':sd if valid else None,'ci95':half,'ci95_low':low,'ci95_high':high,'bootstrap_unstable':unstable,'paired_seeds':len(paired),'seeds':len(values),'budget':g['candidate'][0]['candidate_budget'],'actual_candidate_cost':g['candidate'][0]['total_cost']-g['baseline'][0]['total_cost'],'planned_threat_hp':g['candidate'][0].get('planned_threat_hp'),'candidate_net_hp_removed':statistics.mean(r.get('net_enemy_hp_removed',0) for r in g['candidate'])})
    inventory={r['key']:r for r in report['inventory']};rows=[]
    for key in sorted(inventory):
        chosen=[r for r in scenes if r['key']==key];valid=[r for r in chosen if r['valid']]
        coverage=sum(r['weight'] for r in valid);value=sum(r['weight']*r['score'] for r in valid)/coverage if coverage else None
        accepted=coverage+1.e-9>=profile['minimum_coverage']
        inv=inventory[key];rows.append({'key':key,'name':inv['name'],'tier':inv['tier'],'branch':inv['branch'],'cost':inv['total_cost'],'coverage':coverage,'score':value if accepted else None,'provisional_score':value,'ci95':sum(r['weight']*(r.get('ci95') or 0) for r in valid)/coverage if accepted else None,'status':'measured' if accepted else 'insufficient scenario coverage','absolute_power_points':value*inv['total_cost']/100 if accepted else None,'score_per100_corn':value if accepted else None,'best_scenario':max(valid,key=lambda r:r['score'])['scenario'] if valid else None,'review':bool(accepted and not(profile.get('review_min',75)<=value<=profile.get('review_max',125)))})
    return {'schema':'pigsty.strength.v'+str(profile.get('version',1)),'protocol':report['protocol'],'profile':profile,'scope':'Finite scripted native combat, not full campaign AI/placement acceptance. Baseline and reference are fixed by the native protocol. Missing/saturated pairs do not become fabricated scores.','stages':rows,'scenes':scenes}

def dashboard(out,title,tables,note):
    data=json.dumps(tables,ensure_ascii=False).replace('</','<\\/')
    page=r'''<!doctype html><html lang="zh-CN"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>__TITLE__</title><style>body{background:#f3f6f7;color:#173d34;font:14px system-ui;margin:0}main{max-width:1300px;margin:auto;padding:28px}h1{font-size:27px}p{line-height:1.7;color:#557069}select,input,button{font:inherit;padding:9px;border:1px solid #b6ccc4;border-radius:7px;background:white;margin:0 8px 12px 0}section{background:white;border-radius:12px;padding:16px;overflow:auto}table{border-collapse:collapse;width:100%;white-space:nowrap}td,th{padding:10px;text-align:right;border-bottom:1px solid #e0e9e5}td:first-child,th:first-child{text-align:left}svg{width:100%;max-height:180px}a{color:#18766a}.low{color:#a45d33}</style><main><h1>__TITLE__</h1><p>__NOTE__</p><select id="table"></select><input id="search" placeholder="筛选阶段／场景"><button id="export">导出当前表 CSV</button><section id="body"></section><p>原始数据与配置随本报告保存。分数不自动修改游戏；无有效参考的场景显示为空。</p></main><script>const DATA=__DATA__, $=id=>document.getElementById(id), esc=x=>String(x??'—').replaceAll('&','&amp;').replaceAll('<','&lt;').replaceAll('>','&gt;');let shown=[];Object.keys(DATA).forEach(k=>{let o=document.createElement('option');o.value=k;o.textContent=k;$('table').appendChild(o)});function render(){const q=$('search').value,rows=DATA[$('table').value].filter(r=>!q||JSON.stringify(r).includes(q));const heads=[...new Set(rows.flatMap(r=>Object.keys(r)))];shown=[heads,...rows.map(r=>heads.map(k=>r[k]))];$('body').innerHTML='<table><thead><tr>'+heads.map(k=>'<th>'+esc(k)+'</th>').join('')+'</tr></thead><tbody>'+rows.map(r=>'<tr>'+heads.map(k=>'<td>'+esc(typeof r[k]==='number'?Number.isInteger(r[k])?r[k]:r[k].toFixed(3):typeof r[k]==='object'?JSON.stringify(r[k]):r[k])+'</td>').join('')+'</tr>').join('')+'</tbody></table>'}['table','search'].forEach(k=>$(k).addEventListener(k==='search'?'input':'change',render));$('export').onclick=()=>{let b=new Blob(['\ufeff'+shown.map(r=>r.map(v=>'"'+String(v??'').replaceAll('"','""')+'"').join(',')).join('\n')],{type:'text/csv;charset=utf-8'}),a=document.createElement('a');a.href=URL.createObjectURL(b);a.download='pigsty-analysis.csv';a.click();setTimeout(()=>URL.revokeObjectURL(a.href),1000)};render();</script></html>'''
    (out/'index.html').write_text(page.replace('__TITLE__',html.escape(title)).replace('__NOTE__',html.escape(note)).replace('__DATA__',data))

def score_command(a):
    report=read_report(a.input);profile=json.loads(a.profile.read_text());assert abs(sum(profile['scenario_weights'].values())-1)<1e-6
    result=score(report,profile);a.output.mkdir(parents=True,exist_ok=True);write_json(a.output/'strength.json',result);write_json(a.output/'profile.json',profile);csv_file(a.output/'strength-stages.csv',result['stages']);csv_file(a.output/'strength-scenes.csv',result['scenes'])
    by={r['key']:r for r in result['stages']};marginals=[];portfolios=[]
    for row in result['stages']:
        kind,tier,branch=map(int,row['key'].split('-'));previous=by.get(f'{kind}-{tier-1}-{0 if tier<=3 else branch}')
        if previous:
            dc=row['cost']-previous['cost'];power=row.get('absolute_power_points');old=previous.get('absolute_power_points');gain=(power-old)/dc if dc>0 and power is not None and old is not None else None
            marginals.append({'from':previous['key'],'to':row['key'],'incremental_corn':dc,'marginal_efficiency':gain,'measurement':'cross-budget model estimate; not a direct previous-stage counterfactual','review':gain is not None and not(profile['marginal_review_min']<=gain<=profile['marginal_review_max'])})
        for scene in result['scenes']:
            if scene['key']==row['key']:portfolios.append({k:scene.get(k) for k in ['key','background','scenario','budget','actual_candidate_cost','baseline_outcome','reference_outcome','candidate_outcome','score','valid','reason']})
    result['marginals']=marginals;result['equal_budget']=portfolios;write_json(a.output/'strength.json',result);csv_file(a.output/'upgrade-marginals.csv',marginals);csv_file(a.output/'equal-budget.csv',portfolios)
    dashboard(a.output,'Pigsty：全塔强度横评',{'全阶段横向比较':result['stages'],'升级边际收益':marginals,'等预算组合':portfolios,'场景明细':result['scenes']},result['scope'])
    usable=sum(r['score'] is not None for r in result['stages']);(a.output/'README.md').write_text(f'# 分场景强度\n\n{len(result["stages"])}阶段，{len(result["scenes"])}组成对场景；{usable}阶段达到覆盖门槛。\n\n评分是对固定参考阵容的边际收益；负值表示在该场景不如保留资源，参考饱和时不输出假分。强度不足的覆盖应增加场景，不应以临时改权重掩盖。\n\n{result["scope"]}\n')
    print(json.dumps({'scenes':len(result['scenes']),'rated_stages':usable,'total_stages':len(result['stages'])}))

def levenshtein(a,b):
    row=list(range(len(b)+1))
    for i,x in enumerate(a):
        new=[i+1]
        for j,y in enumerate(b):new.append(min(new[-1]+1,row[j+1]+1,row[j]+(x!=y)))
        row=new
    return row[-1]

def analyze_command(a):
    from playtest_context import map_context, wave_diagnostics
    sources=getattr(a,'inputs',None) or [a.input]
    paths=sorted(set(p.resolve() for source in sources for p in (source.rglob('run.json') if source.is_dir() else [source]) if p.is_file()));runs=[];waves=[];openings=[];timelines=[]
    for path in paths:
        d=json.loads(path.read_text());assert d['schema']=='pigsty.playtest.v1',path
        if d.get('diagnostic',False) and not a.include_diagnostics:continue
        run=path.parent.name;context=map_context(d);stages=d.get('stages',[]);previous={};costed=[]
        for event in stages:
            event=dict(event);sid=event['source'];old=previous.get(sid,0);event['incremental_cost']=max(0,event['invested']-old) if event['action']!='sell' else 0;previous[sid]=event['invested'];costed.append(event)
        for window,chosen in [('first_90_seconds',[e for e in costed if e.get('battle_time',e['time'])<=90]),('first_two_waves',[e for e in costed if e.get('opening_wave',e['wave'])<=2])]:
            first=[e for e in chosen if e['action']=='build'];seq=[e['kind'] for e in first];spend=sum(e['incremental_cost'] for e in chosen);economy=sum(e['incremental_cost'] for e in chosen if e['kind']==0)
            openings.append({'run':run,'window':window,'level':d['level'],'balance':d.get('balance_loaded_stats_sha1'),'diagnostic':d.get('diagnostic',False),'sequence':seq,'upgrade_sequence':[[e['kind'],e['tier'],e['branch'],e['time']] for e in chosen if e['action'] in ['upgrade','specialize','evolve']],'spend':spend,'economy_spend':economy,'economy_share':economy/max(1,spend),'positions':[[e['x'],e['y']] for e in first],'map_hash':context['map_hash'],'end_reason':context['end_reason'],'median_sty_grid_distance':statistics.median(math.hypot(e['x']-12,e['y']-1) for e in first) if first else None})
        runs.append({'run':run,'level':d['level'],'build':d.get('build_sha1'),'balance':d.get('balance_loaded_stats_sha1'),'balance_version':d.get('balance_version','legacy'),'source':str(path),'map_revision':context['map_revision'],'map_hash':context['map_hash'],'map_source':context['map_source'],'end_reason':context['end_reason'],'battle_seconds':d['battle_seconds'],'damage_events':d['damage_events'],'unknown_sources':d['unknown_damage_events'],'peak_pressure':max((x['pressure'] for x in d.get('timeline',[])),default=0),'corn_income':d.get('corn_income',0),'corn_spent':d.get('corn_spent',0),'detail_truncated':d.get('detail_truncated',False)})
        for w,diag in zip(d.get('waves',[]),wave_diagnostics(d,path)):waves.append({'run':run,'level':d['level'],'map_hash':context['map_hash'],**w,**diag})
        for t in d.get('timeline',[]):timelines.append({'run':run,'level':d['level'],**{k:v for k,v in t.items() if k!='totals'}})
    similarity=[]
    for i,x in enumerate(openings):
        for y in openings[i+1:]:
            if x['window']!=y['window']:continue
            similarity.append({'a':x['run'],'b':y['run'],'window':x['window'],'same_balance':x['balance']==y['balance'],'same_map':x['map_hash']==y['map_hash'] and x['map_hash'] is not None,'level_a':x['level'],'level_b':y['level'],'build_sequence_similarity':1-levenshtein(x['sequence'],y['sequence'])/max(1,len(x['sequence']),len(y['sequence'])),'economy_share_difference':abs(x['economy_share']-y['economy_share']),'interpretation':'High similarity is observation, not proof that alternatives cannot win.'})
    a.output.mkdir(parents=True,exist_ok=True);result={'schema':'pigsty.playtest-analysis.v1','runs':runs,'waves':waves,'timeline':timelines,'openings':openings,'similarities':similarity};write_json(a.output/'playtests.json',result)
    for k,rows in result.items():
        if isinstance(rows,list):csv_file(a.output/(k+'.csv'),rows)
    dashboard(a.output,'Pigsty：试玩数据',{'场次':runs,'波次':waves,'压力曲线采样':timelines,'开局':openings,'开局相似度':similarity},'压力是带可调权重的诊断代理值；开局高相似度不证明关卡只有一种解法。详细统计默认本地保存。')
    colors=['#d47c31','#258f82','#7973b0','#c36183'];svg=['<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 1100 330"><rect width="1100" height="330" fill="#f5f8f6"/><text x="40" y="26" font-family="sans-serif" font-size="18">Observed wave pressure / 0–100</text>']
    maximum=max([r['battle_time'] for r in timelines]+[1])
    for i,run in enumerate(runs):
        points=[r for r in timelines if r['run']==run['run'] and r['phase']=='EPigstyPhase::WaveActive'];coords=' '.join(f"{50+q['battle_time']/maximum*1000:.1f},{280-q['pressure']*2.2:.1f}" for q in points)
        svg.append(f'<polyline fill="none" stroke="{colors[i%len(colors)]}" stroke-width="2" points="{coords}"/><text x="{60+i%4*250}" y="{310+i//4*15}" font-family="sans-serif" font-size="11" fill="{colors[i%len(colors)]}">{html.escape(run["run"])}</text>')
    svg.append('</svg>');(a.output/'pressure-curves.svg').write_text(''.join(svg))
    print(json.dumps({'runs':len(runs),'waves':len(waves),'output':str(a.output)},ensure_ascii=False))

def reference_firepower(stages,budget,targets=1,max_slots=6):
    # Exact integer-cost knapsack over corn stages: no queen baseline dependence.
    choices=[s for s in stages if s['kind']==1 and s.get(f'n{targets}_dps60') is not None and s['total_cost']<=budget]
    dp={(0,0):(0.,[])}
    for slots in range(max_slots):
        for (used,n),(dps,keys) in list(dp.items()):
            if n!=slots:continue
            for s in choices:
                cost=used+s['total_cost']
                if cost<=budget and dps+s[f'n{targets}_dps60']>dp.get((cost,n+1),(-1,[]))[0]:dp[(cost,n+1)]=(dps+s[f'n{targets}_dps60'],keys+[s['key']])
    return max(dp.values(),key=lambda v:v[0])

def propose_command(a):
    from candidate_balance_v2 import generate
    return generate(a.input/'report.json' if a.input.is_dir() else a.input, ROOT/'Config/Balance/candidate-v2.json', ROOT/'Docs/Validation/statistics/final/density/density.json', a.output)

def main():
    p=argparse.ArgumentParser(description=__doc__);sub=p.add_subparsers(dest='command',required=True)
    for name,fn in [('score',score_command),('analyze-playtest',analyze_command),('propose',propose_command)]:
        q=sub.add_parser(name);q.add_argument('--input',type=Path,required=True);q.add_argument('--output',type=Path,required=True);q.set_defaults(fn=fn)
        if name=='score':q.add_argument('--profile',type=Path,default=DEFAULT_PROFILE)
        if name=='analyze-playtest':q.add_argument('--include-diagnostics',action='store_true')
    a=p.parse_args();a.fn(a)

if __name__=='__main__':main()
