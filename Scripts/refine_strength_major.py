#!/usr/bin/env python3
"""Extend the six major random branches from five to twenty paired seeds."""
from pathlib import Path
import concurrent.futures,json,subprocess,sys
from ue_tools import ROOT
base=ROOT/'Saved/Validation/map-strength/final-shards/strength.audit.json';out=ROOT/'Saved/Validation/map-strength/refined';out.mkdir(exist_ok=True)
keys=['3-4-1','3-5-1','5-5-2','5-4-1','5-5-1','4-3-2']
def run(key):
 folder=out/key;folder.mkdir(exist_ok=True)
 with (folder/'runner.log').open('w') as f:
  r=subprocess.run([sys.executable,str(ROOT/'Scripts/run_balance_audit.py'),'strength','--strength-v2','--candidate',str(ROOT/'Config/Balance/candidate-v2.json'),'--study',key,'--seeds','20','--resume',str(base),'--batch','20','--output',str(folder)],cwd=ROOT,stdout=f,stderr=subprocess.STDOUT)
 assert r.returncode==0,(key,folder/'runner.log');print('20-seed composite complete:',key,flush=True);return folder/f'strength-study-{key}.audit.json'
with concurrent.futures.ThreadPoolExecutor(max_workers=3) as pool:files=list(pool.map(run,keys))
d=json.loads(base.read_text());cases={tuple(r.get(k) for k in ['study','background','profile','variant','seed']):r for r in d['cases']}
for p in files:
 x=json.loads(p.read_text());assert x['complete'] and x['inventory']==d['inventory']
 for r in x['cases']:cases[tuple(r.get(k) for k in ['study','background','profile','variant','seed'])]=r
d['cases']=list(cases.values());d['expected_cases']=len(cases);d['refined_studies']=keys;d['major_random_seeds']=20;dest=out/'strength.audit.json';dest.write_text(json.dumps(d,separators=(',',':'))+'\n');subprocess.run([sys.executable,str(ROOT/'Scripts/strength_framework.py'),'score','--input',str(dest),'--output',str(ROOT/'Docs/Validation/map-strength/strength')],cwd=ROOT,check=True)
print('Refined full report:',dest,flush=True)
