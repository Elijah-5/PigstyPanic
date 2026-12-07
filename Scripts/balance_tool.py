#!/usr/bin/env python3
"""Reusable native balance snapshots, offline reports and matched-stage comparisons."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import subprocess
import sys
import time
from ue_tools import ROOT

SUITES=['core','random','moving','finite','mechanics','support','budget','strength']

def fingerprints(root=ROOT):
    source=root/'Plugins/PigstyGameplay/Source'
    files=sorted(f for f in source.rglob('*') if f.is_file() and f.suffix in {'.cpp','.h','.inl','.cs'})
    def digest(paths):
        h=hashlib.sha256()
        for f in paths:
            name=str(f.relative_to(root)).encode();payload=f.read_bytes()
            h.update(len(name).to_bytes(8,'big'));h.update(name)
            h.update(len(payload).to_bytes(8,'big'));h.update(payload)
        return h.hexdigest()
    return {'source_sha256':digest(files),
            'balance_asset_sha256':digest([root/'Content/Pigsty/Data/DA_Balance.uasset']),
            'runner_sha256':digest([root/'Scripts/run_balance_audit.py'])}

def validate_resume(old,current):
    for field in ['schema','source_sha256','module_sha256','balance_asset_sha256','runner_sha256','hz','layout']:
        assert field in old and old[field]==current[field],f'{field} changed or missing: create a new snapshot'
    assert not old.get('rejected',False),'Rejected development snapshot: create a new snapshot'

def run_report(raw,out):
    subprocess.run([sys.executable,str(ROOT/'Scripts/analyze_balance_audit.py'),'--input',str(raw),'--output',str(out)],check=True)

def main():
    p=argparse.ArgumentParser(description=__doc__);sub=p.add_subparsers(dest='command',required=True)
    r=sub.add_parser('run',help='Measure current compiled game into a new named snapshot')
    r.add_argument('--name',required=True);r.add_argument('--resume',action='store_true');r.add_argument('--suites',nargs='+',choices=SUITES,default=SUITES)
    r.add_argument('--layout',choices=['queue','compact'],default='queue')
    r.add_argument('--hz',type=int,choices=[30,60,120],default=60);r.add_argument('--batch',type=int,choices=range(1,21),default=12)
    r.add_argument('--skip-build',action='store_true',help='Reuse the existing compiled editor module; this is recorded in snapshot provenance')
    r.add_argument('--root',type=Path,default=ROOT/'Saved/BalanceRuns')
    q=sub.add_parser('report',help='Build a report from existing native results; no game launch')
    q.add_argument('--input',type=Path,required=True);q.add_argument('--output',type=Path,required=True)
    c=sub.add_parser('compare',help='Compare reports with the same benchmark protocol')
    c.add_argument('--base',type=Path,required=True);c.add_argument('--candidate',type=Path,required=True);c.add_argument('--output',type=Path,default=ROOT/'Saved/BalanceRuns/comparison')
    c.add_argument('--flag-percent',type=float,default=20)
    for command in ['score','analyze-playtest','propose']:
        q=sub.add_parser(command,help='Strength framework / local playtest analysis')
        q.add_argument('--input',type=Path,required=True);q.add_argument('--output',type=Path,required=True)
        if command=='score':q.add_argument('--profile',type=Path)
        if command=='analyze-playtest':q.add_argument('--include-diagnostics',action='store_true')
    a=p.parse_args()
    if a.command in ['score','analyze-playtest','propose']:
        subprocess.run([sys.executable,str(ROOT/'Scripts/strength_framework.py'),*sys.argv[1:]],check=True);return
    if a.command=='report':run_report(a.input,a.output);return
    if a.command=='run':
        if not re.fullmatch(r'[A-Za-z0-9][A-Za-z0-9_.-]{0,79}',a.name):p.error('Use a simple snapshot name: letters, digits, dash, underscore or dot')
        folder=a.root/a.name
        if folder.exists() and not a.resume:p.error('Snapshot exists; use a new name or --resume')
        raw=folder/'native';raw.mkdir(parents=True,exist_ok=True)
        provenance=fingerprints()
        if not a.skip_build:subprocess.run([sys.executable,str(ROOT/'Scripts/build_macos.py')],check=True)
        binary=ROOT/'Plugins/PigstyGameplay/Binaries/Mac/UnrealEditor-PigstyGameplay.dylib'
        meta={'schema':'pigsty.balance-snapshot.v2','name':a.name,**provenance,'module_sha256':hashlib.sha256(binary.read_bytes()).hexdigest(),'skip_build':a.skip_build,'layout':a.layout,'hz':a.hz,'started_at':time.strftime('%Y-%m-%dT%H:%M:%S%z'),'complete':False,'requested_suites':a.suites}
        old_path=folder/'snapshot.json'
        if old_path.exists():
            old=json.loads(old_path.read_text());validate_resume(old,meta)
            meta['started_at']=old['started_at']
        old_path.write_text(json.dumps(meta,indent=2)+'\n')
        pending=[]
        for suite in a.suites:
            f=raw/(suite+'.audit.json');proof=raw/(suite+'.json')
            if a.resume and f.exists() and proof.exists() and json.loads(f.read_text()).get('complete') and json.loads(proof.read_text()).get('passed'):continue
            pending.append(suite)
        if pending:
            subprocess.run([sys.executable,str(ROOT/'Scripts/run_balance_audit.py'),*pending,'--hz',str(a.hz),'--layout',a.layout,'--batch',str(a.batch),'--output',str(raw)],check=True)
        if not all((raw/(suite+'.audit.json')).exists() and (raw/(suite+'.json')).exists() for suite in SUITES):
            print('Partial snapshot saved; run --resume with all eight suites to generate the complete report.');return
        run_report(raw,folder/'report')
        result=json.loads((folder/'report/report.json').read_text());meta.update(complete=result['complete'],finished_at=time.strftime('%Y-%m-%dT%H:%M:%S%z'),case_count=result['case_count'])
        old_path.write_text(json.dumps(meta,indent=2)+'\n');print('Snapshot:',folder);return
    def load(path):
        if path.is_dir():
            path=path/'report.json' if (path/'report.json').exists() else path/'report/report.json'
        return json.loads(path.read_text())
    base,candidate=load(a.base),load(a.candidate)
    assert base['schema']==candidate['schema']=='pigsty.balance-report.v1','Incompatible report schema'
    assert base['complete'] and candidate['complete'],'Only compare complete reports'
    assert base['protocol']==candidate['protocol'] and abs(base['time_step_seconds']-candidate['time_step_seconds'])<1.e-6,'Different benchmark protocol or timestep: comparisons would be misleading'
    previous={r['key']:r for r in base['stages']};rows=[]
    old_moving={(r['key'],r['targets']):r for r in base['moving']};new_moving={(r['key'],r['targets']):r for r in candidate['moving']}
    for row in candidate['stages']:
        old=previous.get(row['key'])
        if old is None:continue
        for n in sorted(set(base.get('densities',[1,6])) & set(candidate.get('densities',[1,6]))):
            before,after=old[f'n{n}_dps60'],row[f'n{n}_dps60']
            if before is None or after is None:continue
            pct=(after/before-1)*100 if before else None
            e0,e1=old[f'n{n}_per100'],row[f'n{n}_per100']
            eff=(e1/e0-1)*100 if e0 else None
            m0=old_moving.get((row['key'],n),{}).get('damage_per_pass');m1=new_moving.get((row['key'],n),{}).get('damage_per_pass');motion=(m1/m0-1)*100 if m0 and m1 is not None else None
            rows.append({'key':row['key'],'name':row['name'],'targets':n,'old_cost':old['total_cost'],'new_cost':row['total_cost'],'old_dps60':before,'new_dps60':after,'change_percent':pct,'old_per100':e0,'new_per100':e1,'efficiency_change_percent':eff,'old_moving_damage':m0,'new_moving_damage':m1,'moving_change_percent':motion,'flag':any(v is not None and abs(v)>=a.flag_percent for v in [pct,eff,motion])})
    a.output.mkdir(parents=True,exist_ok=True)
    old_inv={r['key']:r for r in base['inventory']};inventory_changes=[]
    for r in candidate['inventory']:
        old=old_inv.get(r['key'])
        if old and (r['total_cost']!=old['total_cost'] or r['stats']!=old['stats']):inventory_changes.append({'key':r['key'],'old_cost':old['total_cost'],'new_cost':r['total_cost'],'stats_changed':{k:{'before':old['stats'].get(k),'after':v} for k,v in r['stats'].items() if old['stats'].get(k)!=v}})
    result={'schema':'pigsty.balance-comparison.v1','base':str(a.base),'candidate':str(a.candidate),'threshold_percent':a.flag_percent,'note':'Flags request review; they do not prove imbalance or auto-edit gameplay. Compare matching native fixture protocols and timesteps.','rows':rows,'inventory_changes':inventory_changes}
    (a.output/'comparison.json').write_text(json.dumps(result,indent=2,ensure_ascii=False)+'\n')
    from analyze_balance_audit import table,write_csv
    write_csv(a.output/'comparison.csv',rows)
    (a.output/'COMPARISON.md').write_text('# 平衡快照对照\n\n'+result['note']+'\n\n'+table(['阶段','目标数','旧／新造价','旧DPS','新DPS','DPS变化%','性价比变化%','移动伤害变化%','待复核'],[(r['name'],r['targets'],f'{r["old_cost"]}/{r["new_cost"]}',r['old_dps60'],r['new_dps60'],r['change_percent'],r['efficiency_change_percent'],r['moving_change_percent'],r['flag']) for r in rows])+'\n')
    print('Comparison:',a.output)

if __name__=='__main__':main()
