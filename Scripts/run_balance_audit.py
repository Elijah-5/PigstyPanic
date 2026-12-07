#!/usr/bin/env python3
"""Run reproducible native balance fixtures without writing production data or user saves."""
import argparse
import hashlib
import json
from pathlib import Path
import subprocess
import time
from ue_tools import ROOT, WORK, editor_command, environment

SUITES = ['core', 'random', 'moving', 'finite', 'mechanics', 'support', 'budget', 'strength', 'calibration', 'upgrade']

def protected_hashes():
    paths = [ROOT/'Content/Pigsty/Data/DA_Balance.uasset', ROOT/'Content/SaveSeeds/PigstyCampaign.sav',
             ROOT/'Build/PigstyPanic.app/Contents/MacOS/PigstyPanic']
    paths += list((Path.home()/'Library/Application Support/Epic/PigstyPanic/Saved/SaveGames').glob('*.sav'))
    return {str(p): hashlib.sha256(p.read_bytes()).hexdigest() for p in paths if p.is_file()}

def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('suites', nargs='*', choices=SUITES, default=SUITES)
    p.add_argument('--growth',action='store_true',help='Only affected stages and six-building healing fixtures')
    p.add_argument('--strength-v2', action='store_true')
    p.add_argument('--candidate', type=Path, help='Explicit isolated candidate JSON')
    p.add_argument('--queen-impact', type=float)
    p.add_argument('--seeds',type=int,choices=range(1,21),default=5)
    p.add_argument('--study')
    p.add_argument('--resume',type=Path)
    p.add_argument('--shards',type=int,choices=[1,2,3],default=1)
    p.add_argument('--shard-index',type=int,default=0)
    p.add_argument('--layout', choices=['queue','compact'], default='queue')
    p.add_argument('--limit', type=int, default=0)
    p.add_argument('--profile', choices=['normal','fast','dense','armor','holy','fire','economy'])
    p.add_argument('--batch', type=int, choices=range(1,21), default=12)
    p.add_argument('--hz', type=int, choices=[30,60,120], default=60)
    p.add_argument('--timeout', type=int, default=1200)
    p.add_argument('--output', type=Path, default=ROOT/'Saved/Validation/balance-audit')
    args = p.parse_args()
    # UE resolves relative report filenames against its own process directory.
    args.output = args.output.resolve()
    args.output.mkdir(parents=True, exist_ok=True)
    before = protected_hashes(); results = []
    env, _ = environment()
    for suite in args.suites:
        tag = suite + (f'-limit{args.limit}' if args.limit else '') + (f'-{args.hz}hz' if args.hz != 60 else '')
        if args.profile:tag+='-profile-'+args.profile
        if args.study:tag+='-study-'+args.study
        if args.shards>1:tag+=f'-shard{args.shard_index}of{args.shards}'
        report = args.output/(tag+'.json'); detailed = args.output/(tag+'.audit.json')
        log_tag=tag+('-compact' if args.layout=='compact' else '')
        log = WORK/('balance-audit-'+log_tag+'.log')
        for f in [report, detailed]:
            if f.exists(): f.unlink()
        flags = ['-game', '-PigstySmoke=balance-audit', '-PigstyLevel=15', '-PigstyAllUnlocks',
                 '-PigstyAuditSuite='+suite, '-PigstyAuditLayout='+args.layout, '-PigstyAuditSeeds='+str(args.seeds), '-PigstyReport='+str(report), '-abslog='+str(log),
                 '-UserDir='+str(WORK/('balance-audit-'+log_tag+'-profile')), '-NoSound', '-NoVSync',
                 '-UseFixedTimeStep', '-FPS='+str(args.hz), '-PigstyAuditBatch='+str(args.batch)]
        if args.growth:flags+=['-PigstyGrowthAudit']
        if args.strength_v2: flags += ['-PigstyStrengthV2']
        if args.study:flags += ['-PigstyAuditStudy='+args.study]
        if args.resume:flags += ['-PigstyAuditResume='+str(args.resume.resolve())]
        if args.shards>1:flags += ['-PigstyAuditShards='+str(args.shards),'-PigstyAuditShard='+str(args.shard_index)]
        if args.candidate: flags += ['-PigstyBalanceCandidate='+str(args.candidate.resolve())]
        if args.queen_impact is not None: flags += ['-PigstyQueenImpact='+str(args.queen_impact)]
        if args.limit: flags += ['-PigstyAuditLimit='+str(args.limit)]
        if args.profile: flags += ['-PigstyAuditProfile='+args.profile]
        print(f'RUN {suite}: {log}', flush=True)
        started = time.monotonic()
        with log.with_suffix('.stdout.log').open('w') as stream:
            r = subprocess.run(editor_command('/Game/Maps/Farm', *flags), cwd=ROOT, env=env,
                               stdout=stream, stderr=subprocess.STDOUT, timeout=max(args.timeout,3600) if suite=='strength' else args.timeout)
        if r.returncode or not report.exists() or not detailed.exists():
            if log.exists():
                print('\n'.join(l for l in log.read_text(errors='replace').splitlines()
                                if any(k in l for k in ['Error:', 'Fatal', 'PIGSTY_AUDIT', 'PIGSTY_CHECK']))[-7000:])
            raise SystemExit(f'{suite}: exit {r.returncode}, report missing or failed')
        proof = json.loads(report.read_text()); data = json.loads(detailed.read_text())
        assert proof['passed'] and not proof['failures'], proof['failures']
        assert data['build_errors'] == 0 and data['cases'], suite
        assert len(data['inventory']) == (46 if args.candidate else 45), 'incomplete stage inventory'
        assert protected_hashes() == before, 'Production app, balance asset, or user saves changed'
        row = {'suite': suite, 'cases': len(data['cases']), 'passed': True,
               'wall_seconds': round(time.monotonic()-started, 2), 'native_log': str(log),
               'report': str(detailed), 'hz': args.hz, 'layout': args.layout}
        results.append(row); print(json.dumps(row), flush=True)
    receipt = {'suites': results, 'protected_hashes': before, 'protected_files_unchanged': protected_hashes()==before,
               'production_balance_changed': False, 'app_replaced': False,
               'scope': 'Controlled native fixtures, not campaign difficulty acceptance.'}
    (args.output/('receipt'+(f'-limit{args.limit}' if args.limit else '')+f'-{args.hz}hz.json')).write_text(json.dumps(receipt, indent=2)+'\n')
    print('Protected production files and user saves unchanged.', flush=True)

if __name__ == '__main__': main()
