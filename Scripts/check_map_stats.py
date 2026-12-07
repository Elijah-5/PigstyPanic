#!/usr/bin/env python3
"""Basic map, telemetry and UI checks in an isolated profile; no campaign autoplay."""
import argparse,json,subprocess,hashlib
from pathlib import Path
from ue_tools import ROOT,WORK,editor_command,environment
from run_balance_audit import protected_hashes
p=argparse.ArgumentParser();p.add_argument('--app',type=Path);p.add_argument('--scenario',default='map-stats-basic');p.add_argument('--level',type=int,default=11);p.add_argument('--render',action='store_true');p.add_argument('--res',default='1280x800');a=p.parse_args()
out=ROOT/'Saved/Validation/map-strength';out.mkdir(parents=True,exist_ok=True);tag=a.scenario+('-packaged' if a.app else '')+('-'+a.res if a.render else '');report=out/(tag+'.json');log=WORK/(tag+'.log');before=protected_hashes();env,_=environment();w,h=a.res.split('x')
flags=['-game','-PigstySmoke='+a.scenario,'-PigstyLevel='+str(a.level),'-PigstyAllUnlocks','-PigstyReport='+str(report),'-abslog='+str(log),'-UserDir='+str(WORK/('map-strength-'+tag+'-profile')),'-UseFixedTimeStep','-FPS=60','-ResX='+w,'-ResY='+h,'-Windowed','-PigstyScreenshot='+str(out/(tag+'.png'))]
if a.scenario=='telemetry-stress':flags=[x for x in flags if x not in ['-UseFixedTimeStep','-FPS=60']]
if not a.app:flags+=['-PigstyBalanceCandidate='+str(ROOT/'Config/Balance/candidate-v2.json')]
command=[str(a.app/'Contents/MacOS/PigstyPanic'),'/Game/Maps/Farm','-unattended','-nosound',*flags,*(['-RenderOffscreen'] if a.render else ['-NullRHI'])] if a.app else editor_command('/Game/Maps/Farm',*flags,*(['-RenderOffscreen'] if a.render else []),render=a.render)
with (out/(tag+'.stdout.log')).open('w') as f:r=subprocess.run(command,cwd=ROOT,env=env,stdout=f,stderr=subprocess.STDOUT,timeout=240)
if r.returncode or not report.exists():
 print('\n'.join(x for x in log.read_text(errors='replace').splitlines() if any(k in x for k in ['Error:','Fatal','PIGSTY_CHECK','PIGSTY_READY']))[-5000:]);raise SystemExit(r.returncode or 1)
d=json.loads(report.read_text());print(json.dumps(d,indent=2));assert d['passed'],d;assert protected_hashes()==before,'Protected production files changed'
if a.app:d['tested_executable_sha256']=hashlib.sha256((a.app/'Contents/MacOS/PigstyPanic').read_bytes()).hexdigest();d['process_exit_code']=r.returncode;report.write_text(json.dumps(d,indent=2)+'\n')
(out/('protected-'+tag+'.json')).write_text(json.dumps(dict(unchanged=True,hashes=before),indent=2)+'\n')
