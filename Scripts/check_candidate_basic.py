#!/usr/bin/env python3
"""One targeted native smoke, isolated profile, with protected-file proof."""
import argparse,json,subprocess
from pathlib import Path
from ue_tools import ROOT,WORK,environment,editor_command
from run_balance_audit import protected_hashes
parser=argparse.ArgumentParser();parser.add_argument('--app',type=Path);args=parser.parse_args()
out=ROOT/'Saved/Validation/balance-v2';out.mkdir(parents=True,exist_ok=True)
env,_=environment();before=protected_hashes();tag='packaged-basic' if args.app else 'basic';report=out/(tag+'.json');log=WORK/(tag+'.log')
flags=['-game','-PigstySmoke=candidate-basic','-PigstyLevel=15','-PigstyAllUnlocks','-PigstyBalanceCandidate='+str(ROOT/'Config/Balance/candidate-v2.json'),'-PigstyReport='+str(report),'-abslog='+str(log),'-UserDir='+str(WORK/'candidate-basic-profile'),'-UseFixedTimeStep','-FPS=60']
if args.app:flags=[x for x in flags if not x.startswith('-PigstyBalanceCandidate=')]
command=[str(args.app/'Contents/MacOS/PigstyPanic'),'/Game/Maps/Farm','-NullRHI','-unattended','-nosound',*flags] if args.app else editor_command('/Game/Maps/Farm',*flags)
with (out/(tag+'.stdout.log')).open('w') as stream:r=subprocess.run(command,cwd=ROOT,env=env,stdout=stream,stderr=subprocess.STDOUT,timeout=180)
if r.returncode or not report.exists():
 print('\n'.join(x for x in log.read_text(errors='replace').splitlines() if 'Error:' in x or 'PIGSTY_CHECK' in x)[-5000:]);raise SystemExit(r.returncode or 1)
d=json.loads(report.read_text());print(json.dumps(d,indent=2));assert d['passed'],d
assert protected_hashes()==before,'Protected files changed'
(out/('protected-'+tag+'.json')).write_text(json.dumps(dict(unchanged=True,hashes=before),indent=2)+'\n')
