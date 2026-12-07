#!/usr/bin/env python3
"""Unobstructed route-window estimates, not a combat simulation or balance verdict."""
import argparse,collections,csv,hashlib,json,math
from pathlib import Path
from author_strategy_maps import geometry
ROOT=Path(__file__).resolve().parents[1]
def windows(route,cell):
 _,samples,_=geometry(route);distance=0;intervals=[];start=None
 for columns,step in samples:
  visible=any(math.dist((cell['x']*2,cell['y']*2),p)<=7 for p in columns)
  if visible and start is None:start=distance
  if not visible and start is not None:intervals.append((start,distance));start=None
  distance+=step
 if start is not None:intervals.append((start,distance))
 return intervals

def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--input',type=Path,required=True);p.add_argument('--output',type=Path,default=ROOT/'Docs/Validation/core-defense/arrivals');a=p.parse_args();d=json.loads(a.input.read_text());speed={e['kind']:e['speed']/100 for e in d['invaders']};rows=[];peaks=[]
 for level,l in enumerate(d['levels'],1):
  if level<10:continue
  m=d['maps'][l['mapIndex']];routes=m['routes']
  for wn,w in enumerate(l['waves'],1):
   for zone in m['strategyZones']:
    intervals={lane:windows(r,zone['cell'])for lane,r in enumerate(routes)};groups=collections.defaultdict(list);visits=[];conditional=0
    for s in w['spawns']:
     if s.get('afterBossDefeats',0)>0:conditional+=1;continue
     v=speed[s['kind']]*(.4 if s['tier']==5 else 1)
     for begin,end in intervals[s['lane']]:
      entry=s['atTime']+begin/v;leave=s['atTime']+end/v
      groups[s['squad']].append((entry,leave,s['lane']));visits.append((entry,1,s['lane']));visits.append((leave,-1,s['lane']))
    for squad,entries in groups.items():
     forms=w['formations'];label=forms[squad]['label']if 0<=squad<len(forms)else 'ungrouped'
     rows.append(dict(level=level,wave=wn,zone=zone['label'],map_revision=m['revision'],squad=squad,label=label,first_entry_s=round(min(x[0]for x in entries),2),last_exit_s=round(max(x[1]for x in entries),2),crossings=len(entries),lanes=sorted(set(x[2]+1 for x in entries))))
    alive=collections.Counter();maximum=0;at=0;lane_count=0
    for t,delta,lane in sorted(visits,key=lambda x:(x[0],x[1])):
     alive[lane]+=delta
     if sum(alive.values())>maximum:maximum=sum(alive.values());at=t;lane_count=sum(x>0 for x in alive.values())
    peaks.append(dict(level=level,wave=wn,zone=zone['label'],estimated_peak_enemies=maximum,estimated_peak_at_s=round(at,2),lanes_at_peak=lane_count,conditional_spawns_not_predicted=conditional))
 a.output.mkdir(parents=True,exist_ok=True)
 result=dict(version=d['version'],source_sha256=hashlib.sha256(a.input.read_bytes()).hexdigest(),assumptions=['7m tower at each authored zone centre; sampled travel columns.','Free marching: no walls, slowing, crowd pacing, captain/farmer haste or engagement slow.','Conditional boss relays are not assigned invented start times.','These are geometry estimates, not observed pressure or proof that an opening wins.'],formations=rows,peaks=peaks)
 (a.output/'arrivals.json').write_text(json.dumps(result,ensure_ascii=False,indent=2)+'\n')
 for name,data in [('formations',rows),('peaks',peaks)]:
  with (a.output/(name+'.csv')).open('w') as f:w=csv.DictWriter(f,fieldnames=list(data[0]));w.writeheader();w.writerows(data)
 print(json.dumps({'formations':len(rows),'peaks':len(peaks),'output':str(a.output)}))
if __name__=='__main__':main()
