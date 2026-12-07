#!/usr/bin/env python3
"""Repair only invalid holy encounters, retaining immutable native sources and explicit provenance."""
import argparse,hashlib,json,shutil,subprocess,time
from pathlib import Path
from balance_tool import fingerprints,ROOT

def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def key(r):return tuple(r[k] for k in ['study','background','profile','variant','seed'])
def write(p,d):p.write_text(json.dumps(d,indent=2,ensure_ascii=False)+'\n')

def main():
    p=argparse.ArgumentParser();p.add_argument('--base',type=Path,required=True);p.add_argument('--output',type=Path,required=True);a=p.parse_args();a.base=a.base.resolve();a.output=a.output.resolve();a.output.mkdir(parents=True,exist_ok=True)
    repair=a.output/'holy-repair';repair.mkdir(exist_ok=True)
    compiled=fingerprints();binary=ROOT/'Plugins/PigstyGameplay/Binaries/Mac/UnrealEditor-PigstyGameplay.dylib';compiled['module_sha256']=sha(binary)
    shutil.copytree(ROOT/'Plugins/PigstyGameplay/Source',a.output/'repair-source/Plugins/PigstyGameplay/Source',dirs_exist_ok=True)
    write(a.output/'repair-build.json',compiled)
    subprocess.run(['python3',str(ROOT/'Scripts/run_balance_audit.py'),'strength','--profile','holy','--batch','20','--output',str(repair)],check=True)
    assert fingerprints()=={k:v for k,v in compiled.items() if k!='module_sha256'} and sha(binary)==compiled['module_sha256'],'Code changed during repair'
    base=json.loads((a.base/'native/strength.audit.json').read_text());fixed=json.loads((repair/'strength-profile-holy.audit.json').read_text());proof=json.loads((repair/'strength-profile-holy.json').read_text());oldproof=json.loads((a.base/'native/strength.json').read_text())
    assert proof['passed'] and len(proof['checks'])>=5 and fixed['complete'] and fixed['build_errors']==0
    assert base['inventory']==fixed['inventory'] and abs(base['time_step_seconds']-fixed['time_step_seconds'])<1e-8
    wanted={key(r) for r in base['cases'] if r['profile']=='holy'};replacement={key(r):r for r in fixed['cases']}
    assert len(fixed['cases'])==650 and set(replacement)==wanted,'Replacement keys differ from precisely the affected 650 cases'
    native=a.output/'native';sources=native/'sources';sources.mkdir(parents=True,exist_ok=True)
    for folder,name,target in [(a.base/'native','strength.audit.json','base-strength.audit.json'),(a.base/'native','strength.json','base-strength.json'),(repair,'strength-profile-holy.audit.json','repair-strength.audit.json'),(repair,'strength-profile-holy.json','repair-strength.json')]:shutil.copy2(folder/name,sources/target)
    cases=[]
    for row in base['cases']:
        row=dict(replacement[key(row)] if row['profile']=='holy' else row);row['measurement_origin']='holy-repair' if row['profile']=='holy' else 'base'
        assert row['duration']>0 and (row['duration']+.02>=(240 if row['profile']=='economy' else 60) or row['objective_health']<=0),row
        cases.append(row)
    merged=dict(base);merged.update(origin='composite native data',cases=cases,complete=True,repair_note='Only holy encounters replaced; all other native case payloads preserved. Source files and builds are immutable and separately hashed.')
    write(native/'strength.audit.json',merged)
    write(native/'strength.json',{'schema':'pigsty.composite-proof.v1','origin':'two native receipts plus replacement integrity checks','passed':True,'failures':[],'checks':oldproof['checks']+proof['checks']+['replacement keys equal all 650 holy cases; every encounter duration ends at its horizon or objective defeat']})
    for f in (a.base/'native').iterdir():
        if f.is_file() and not f.name.startswith('strength') and f.name!='repair-manifest.json':shutil.copy2(f,native/f.name)
    manifest={'schema':'pigsty.audit-repair.v1','protocol':'queue75-moving108-cold60-strength-v4','native_protocol':base['protocol'],'repair_protocol':fixed['protocol'],'affected_profile':'holy','replaced_cases':650,'base_snapshot':json.loads((a.base/'snapshot.json').read_text()),'repair_build':compiled,'source_hashes':{str(f.relative_to(native)):sha(f) for f in sources.iterdir()},'assembled_strength_sha256':sha(native/'strength.audit.json'),'unmodified_suite_hashes':{f.name:sha(f) for f in native.glob('*.audit.json') if f.name!='strength.audit.json'}}
    write(native/'repair-manifest.json',manifest)
    shutil.copytree(a.base/'compiled-source',a.output/'compiled-source',dirs_exist_ok=True)
    subprocess.run(['python3',str(ROOT/'Scripts/analyze_balance_audit.py'),'--input',str(native),'--output',str(a.output/'report')],check=True)
    result=json.loads((a.output/'report/report.json').read_text());meta={'schema':'pigsty.balance-snapshot.composite.v1','name':a.output.name,'complete':result['complete'],'case_count':result['case_count'],'protocol':manifest['protocol'],'composite':True,'base_build':manifest['base_snapshot'],'repair_build':compiled,'source_sha256':manifest['base_snapshot']['source_sha256'],'balance_asset_sha256':compiled['balance_asset_sha256'],'module_sha256':manifest['base_snapshot']['module_sha256'],'note':'Use per-source manifest. This snapshot does not claim a single binary produced every case.','finished_at':time.strftime('%Y-%m-%dT%H:%M:%S%z')};write(a.output/'snapshot.json',meta)
    print(json.dumps({'complete':result['complete'],'cases':result['case_count'],'repaired_cases':650,'output':str(a.output)}))
if __name__=='__main__':main()
