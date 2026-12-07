#!/usr/bin/env python3
"""Fit direct queen impact from two native timing runs; no guessed composite score."""
import argparse,json,statistics,hashlib
from pathlib import Path

def fit(zero,hundred,config):
    def group(path):
        d=json.loads(path.read_text());assert d['complete'] and d['build_errors']==0
        out={}
        for r in d['cases']:
            key=r['loadout'][0]['key'];out.setdefault(key,[]).append(r)
        assert set(out)=={'5-3-2','5-4-2','5-5-2'}
        assert all(len(rows)==20 for rows in out.values())
        return out
    a,b=group(zero),group(hundred);rows=[]
    for s in config['stages']:
        if s['kind']!=5 or s['branch']!=2 or s['tier']<3:continue
        k=f"5-{s['tier']}-2";d0=statistics.mean(r['dps60'] for r in a[k]);d100=statistics.mean(r['dps60'] for r in b[k]);assert d100>d0
        target=s['stats']['QueenTargetDPS'];impact=round(max(0,100*(target-d0)/(d100-d0)),1)
        s['stats']['QueenImpactDamage']=impact
        rows.append(dict(key=k,target=target,zero_dps60=d0,hundred_dps60=d100,impact=impact,predicted_dps60=d0+(d100-d0)*impact/100,seeds=20))
    return rows

def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--zero',type=Path,required=True);p.add_argument('--hundred',type=Path,required=True);p.add_argument('--config',type=Path,required=True);p.add_argument('--receipt',type=Path,required=True);p.add_argument('--apply',action='store_true');a=p.parse_args()
    cfg=json.loads(a.config.read_text());rows=fit(a.zero,a.hundred,cfg)
    if a.apply:a.config.write_text(json.dumps(cfg,indent=2)+'\n')
    receipt=dict(schema='pigsty.queen-calibration.v2',method='native zero/100 linear response, 60s, same 20 seeds',applied=a.apply,rows=rows,sources={str(f):hashlib.sha256(f.read_bytes()).hexdigest() for f in [a.zero,a.hundred]})
    a.receipt.parent.mkdir(parents=True,exist_ok=True);a.receipt.write_text(json.dumps(receipt,indent=2)+'\n');print(json.dumps(rows,indent=2))
if __name__=='__main__':main()
