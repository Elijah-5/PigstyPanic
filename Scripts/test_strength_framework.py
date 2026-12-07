#!/usr/bin/env python3
"""Tests for scoring mistakes that would create misleading balance decisions."""
import copy
import json
from pathlib import Path
from strength_framework import score, outcome, levenshtein, reference_firepower
from balance_candidate import mortar_dps

root=Path(__file__).resolve().parents[1]
profile=json.loads((root/'Config/Balance/strength-v1.json').read_text())
inv={'key':'1-1-0','name':'Corn','tier':1,'branch':0,'total_cost':60}
def row(variant,n,a,e=0):return {'study':'1-1-0','background':'corn','profile':'normal','variant':variant,'candidate_budget':60,'neutralized':n,'asset_retention':a,'unspent':e,'corn_generated':0,'corn_reinvested':0,'total_cost':100 if variant=='baseline' else 160,'duration':60,'objective_health':400,'enemy_tier':1}
data={'protocol':'test','inventory':[inv],'strength_records':[row('baseline',.2,.4),row('reference',.7,.8),row('candidate',.7,.8)]}
cfg=copy.deepcopy(profile);cfg['minimum_coverage']=.09
result=score(data,cfg);assert abs(result['stages'][0]['score']-100)<1e-8
checks=['a candidate identical to the reference scores exactly one hundred']
support=copy.deepcopy(data);support['strength_records'][-1]['neutralized']=.2;support['strength_records'][-1]['asset_retention']=1
assert score(support,cfg)['stages'][0]['score']>0
checks.append('protection alone earns measured paired utility without inventing DPS')
bad=copy.deepcopy(data);bad['strength_records'][1]=row('reference',.2,.4)
assert score(bad,cfg)['stages'][0]['score'] is None
checks.append('saturated or non-improving references cannot produce a false strength score')
assert score(data,profile)['stages'][0]['score'] is None
checks.append('insufficient scenario coverage remains explicitly provisional')
assert levenshtein([0,0,1],[0,0,1])==0 and levenshtein([0,0,1],[1,1,1])==2
checks.append('opening similarity distinguishes repeated and different build sequences')
choices=[{'kind':1,'key':'cheap','total_cost':60,'n1_dps60':30},{'kind':1,'key':'large','total_cost':150,'n1_dps60':70}]
dps,keys=reference_firepower(choices,180);assert dps==90 and len(keys)==3
checks.append('equal-budget reference uses legal integer costs and retains unused corn')
assert result['stages'][0]['score_per100_corn']==100 and result['stages'][0]['absolute_power_points']==60
checks.append('an equal-budget index is not divided by tower cost a second time')
v={'damage':100,'radius':450,'interval':5,'nuclearchance':0,'superchance':0,'nucleardamage':0,'nuclearradius':0,'superdamage':0,'superradius':0,'middamage':.75,'edgedamage':.5,'clustercount':4,'clusterdamage':30}
assert mortar_dps(v,1,'compact',True,False)==20 and mortar_dps(v,4,'compact',True,False)==98
checks.append('candidate cluster follow-ups exclude the primary and do not concentrate on one enemy')
v['clustercount']=0
assert mortar_dps(v,4,'compact',True,False)==80 and 20<mortar_dps(v,4,'compact',True,True)<80
checks.append('flat crowd splash and primary-focused heavy splash have different scaling')
print(json.dumps({'passed':True,'checks':checks},indent=2))

v3=json.loads((root/'Config/Balance/strength-v3.json').read_text());ledger=row('candidate',.5,.5);ledger.update(cash_available=20,candidate_resale_value=36,corn_generated=9999,corn_reinvested=9999)
a=outcome(ledger,v3);ledger['corn_generated']=0;ledger['corn_reinvested']=0
assert a==outcome(ledger,v3)
assert abs(a-(.6*.5+.3*.5+.1*56/60))<1e-9
print('V3 ledger: no duplicate income or reinvestment; cash and resale counted exactly once.')

fixed=json.loads((root/'Config/Balance/strength-v4.json').read_text());dead=dict(ledger,objective_health=0,neutralized=.5,neutralized_fixed_horizon=.25)
assert abs(outcome(dead,fixed)-(.6*.25+.3*.5))<1e-9
print('V4: defeat cannot earn unspent-wealth credit; fixed-horizon threat is used.')
