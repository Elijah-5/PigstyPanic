#!/usr/bin/env python3
"""Run and merge native strength shards, then produce the reusable score dashboard."""
import argparse,json,subprocess,sys,time,re
from pathlib import Path
from ue_tools import ROOT,WORK
p=argparse.ArgumentParser();p.add_argument('--resume',type=Path);p.add_argument('--seeds',type=int,default=5);p.add_argument('--output',type=Path,default=ROOT/'Saved/Validation/map-strength/shards');p.add_argument('--report',type=Path,default=ROOT/'Docs/Validation/map-strength/strength');a=p.parse_args();a.output=a.output.resolve();a.output.mkdir(parents=True,exist_ok=True)
children=[];started=time.monotonic()
for i in range(3):
 out=a.output/f'shard{i}';out.mkdir(exist_ok=True);f=(out/'runner.log').open('w');cmd=[sys.executable,str(ROOT/'Scripts/run_balance_audit.py'),'strength','--strength-v2','--candidate',str(ROOT/'Config/Balance/candidate-v2.json'),'--seeds',str(a.seeds),'--shards','3','--shard-index',str(i),'--batch','20','--output',str(out)]
 if a.resume:cmd+=['--resume',str(a.resume.resolve())]
 children.append((subprocess.Popen(cmd,cwd=ROOT,stdout=f,stderr=subprocess.STDOUT),f,out,i));print('Started native shard',i,flush=True)
while any(c.poll() is None for c,f,o,i in children):
 time.sleep(15);parts=[]
 for c,f,o,i in children:
  log=WORK/f'balance-audit-strength-shard{i}of3.log';s=log.read_text(errors='replace')[-10000:] if log.exists() else '';m=re.findall(r'PIGSTY_AUDIT_CASE (\d+)/(\d+)',s);parts.append(f'{i}: '+('/'.join(m[-1]) if m else 'starting')+(' done' if c.poll()==0 else ''))
 print(' | '.join(parts),flush=True)
for c,f,o,i in children:
 f.close()
 if c.returncode:raise SystemExit(f'Shard {i} failed; inspect {o}/runner.log')
reports=[json.loads((o/f'strength-shard{i}of3.audit.json').read_text()) for c,f,o,i in children];result=dict(reports[0]);result['cases']=[];seen=set()
for d in reports:
 assert d['complete'] and d['protocol']==result['protocol'] and d['inventory']==result['inventory']
 for r in d['cases']:
  key=tuple(r.get(k) for k in ['study','background','profile','variant','seed']);assert key not in seen,key;seen.add(key);result['cases'].append(r)
result['unique_fixture_count']=sum(d['unique_fixture_count'] for d in reports);result['expected_cases']=len(result['cases']);result['native_shards']=3;result['complete']=True;result['wall_seconds']=time.monotonic()-started
merged=a.output/'strength.audit.json';merged.write_text(json.dumps(result,ensure_ascii=False,separators=(',',':'))+'\n');subprocess.run([sys.executable,str(ROOT/'Scripts/strength_framework.py'),'score','--input',str(merged),'--output',str(a.report)],cwd=ROOT,check=True)
(a.report/'measurement-receipt.json').write_text(json.dumps({'native_cases':len(result['cases']),'unique_fixtures':result['unique_fixture_count'],'stages':len(result['inventory']),'complete':True,'seeds':a.seeds,'hz':60,'wall_seconds':result['wall_seconds'],'source':str(merged)},indent=2)+'\n');print('Complete:',merged,flush=True)
