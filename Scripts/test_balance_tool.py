#!/usr/bin/env python3
"""Integration checks for snapshot comparisons that could otherwise mislead balancing."""
import argparse
import copy
import json
from pathlib import Path
import subprocess
import sys
import tempfile
from balance_tool import validate_resume

ROOT=Path(__file__).resolve().parents[1]

def main():
    p=argparse.ArgumentParser();p.add_argument('--report',type=Path,required=True);a=p.parse_args()
    base=json.loads(a.report.read_text());assert base['complete']
    passed=[]
    with tempfile.TemporaryDirectory(prefix='pigsty-balance-tool-') as temp:
        temp=Path(temp);b=temp/'base.json';c=temp/'candidate.json';b.write_text(json.dumps(base))
        def compare(data,success=True):
            c.write_text(json.dumps(data));out=temp/'comparison'
            result=subprocess.run([sys.executable,str(ROOT/'Scripts/balance_tool.py'),'compare','--base',str(b),'--candidate',str(c),'--output',str(out)],capture_output=True,text=True)
            assert (result.returncode==0)==success,(result.stdout,result.stderr)
            return json.loads((out/'comparison.json').read_text()) if success else None
        identical=compare(base);assert not any(r['flag'] for r in identical['rows']);assert not identical['inventory_changes'];passed.append('identical snapshots produce no false changes')
        candidate=copy.deepcopy(base);stage=candidate['stages'][0];stage['total_cost']*=2
        for n in base.get('densities',[1,6]):stage[f'n{n}_per100']/=2
        candidate['inventory'][next(i for i,r in enumerate(candidate['inventory']) if r['key']==stage['key'])]['total_cost']*=2
        priced=compare(candidate);matched=[r for r in priced['rows'] if r['key']==stage['key']]
        assert matched and all(r['flag'] and abs(r['efficiency_change_percent']+50)<.001 for r in matched);passed.append('price-only loss of efficiency is flagged even when DPS is unchanged')
        candidate=copy.deepcopy(base);candidate['time_step_seconds']*=2;compare(candidate,False);passed.append('different timesteps are rejected')
        candidate=copy.deepcopy(base);candidate['protocol']='different-protocol';compare(candidate,False);passed.append('different scenario protocols are rejected')
        candidate=copy.deepcopy(base);candidate['complete']=False;compare(candidate,False);passed.append('partial snapshots are rejected')
        meta={'schema':'pigsty.balance-snapshot.v2','source_sha256':'source','module_sha256':'module','balance_asset_sha256':'asset','runner_sha256':'runner','hz':60,'layout':'queue'}
        validate_resume(meta,meta)
        for field in ['source_sha256','module_sha256','balance_asset_sha256','runner_sha256','hz','layout']:
            changed=dict(meta);changed[field]='changed'
            try:validate_resume(meta,changed)
            except AssertionError:pass
            else:raise AssertionError('Incompatible resume accepted: '+field)
        passed.append('resume rejects changed source, module, balance asset, runner or timestep')
    print(json.dumps({'passed':True,'checks':passed},indent=2))

if __name__=='__main__':main()
