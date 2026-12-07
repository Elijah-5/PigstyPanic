"""Meaningful safety checks for geometry, scoring coverage and marginal accounting."""
import copy,json,math
from pathlib import Path
from candidate_balance_v2 import stages,distances,falloff,mortar
from strength_framework import score
root=Path(__file__).resolve().parents[1];cfg=json.loads((root/'Config/Balance/candidate-v2.json').read_text());base=json.loads((root/'Docs/Validation/statistics/final/audit/report.json').read_text());inv=stages(base,cfg);by={r['key']:r for r in inv}
assert len(inv)==46 and by['0-3-1']['cost']==175 and by['0-3-2']['cost']==130
assert by['5-5-1']['cost']==950 and by['5-5-2']['cost']==1280 and by['1-5-2']['cost']==885
assert distances(1,'compact')==[.6] and distances(4,'compact')[-1]>.75
for core,radius in [(.65,7),(.9,10)]:
 assert falloff(core,core,radius,True)==1 and math.isclose(falloff(2,core,radius,True),.35) and math.isclose(falloff(radius,core,radius,True),.15)
 assert math.isclose(falloff(2-1e-8,core,radius,True),falloff(2+1e-8,core,radius,True),abs_tol=1e-7)
assert math.isclose(mortar(by['3-5-1']['stats'],1,'queue',60),212.5,abs_tol=1e-4)
assert mortar(by['3-5-2']['stats'],8,'compact',60)>mortar(by['3-5-1']['stats'],8,'compact',60)
p=json.loads((root/'Config/Balance/strength-v2.json').read_text());records=[]
for scene in p['scenario_weights']:
 for bg,bw in p['background_weights'].items():
  for horizon,hw in p['horizon_weights'].items():
   for variant,val in [('baseline',.2),('reference',.7),('candidate',.7)]:records.append(dict(study='1-1-0',background=bg+'/'+horizon,profile=scene,variant=variant,candidate_budget=60,neutralized=val,asset_retention=val,unspent=0,corn_generated=0,corn_reinvested=0,total_cost=100 if variant=='baseline' else 160,duration=float(horizon),objective_health=400,enemy_tier=1,horizon_weight=hw,background_weight=bw))
r=score(dict(protocol='strength-v5',inventory=[dict(key='1-1-0',name='Corn',tier=1,branch=0,total_cost=60)],strength_records=records),p)
assert math.isclose(r['stages'][0]['coverage'],1) and math.isclose(r['stages'][0]['score'],100)
bad=copy.deepcopy(records)
for row in bad:row['background']='corn'
try:score(dict(protocol='old',inventory=[],strength_records=bad),p)
except AssertionError:pass
else:raise AssertionError('V2 accepted incomplete V1 scenes')
print('PASS: 46-stage branch prices, centerline geometry, continuous nuclear cores, crowd crossover, weighted coverage and V1 rejection')
