#!/usr/bin/env python3
"""Install the verified art-only update atomically, keeping user saves byte-identical."""
from pathlib import Path
import hashlib,json,os,shutil,subprocess,time
ROOT=Path(__file__).resolve().parents[1];SOURCE=ROOT/'Build/BalanceCandidate/PigstyPanic.app';TARGET=ROOT/'Build/PigstyPanic.app';OUT=ROOT/'Docs/Validation/tier5-evolution';OUT.mkdir(parents=True,exist_ok=True)
def sha(p):
 h=hashlib.sha256()
 with p.open('rb') as f:
  for b in iter(lambda:f.read(1024*1024),b''):h.update(b)
 return h.hexdigest()
def manifest(p):return {str(f.relative_to(p)):os.readlink(f) if f.is_symlink() else sha(f) for f in p.rglob('*') if f.is_file() or f.is_symlink()}
proofs=['evolution-rules-packaged','evolution-preview-packaged-1600x1000','healing-storage-rules-packaged']
for name in proofs:
 d=json.loads((ROOT/'Saved/Validation/map-strength'/(name+'.json')).read_text());assert d['passed'] and not d['failures'],name;assert d.get('tested_executable_sha256')==sha(SOURCE/'Contents/MacOS/PigstyPanic'),('stale or unbound proof',name)
log=Path('/private/tmp/pigsty-panic-ue52/evolution-preview-packaged-1600x1000.log').read_text(errors='replace');assert 'Failed to compile Material' not in log and 'Missing global shader' not in log
baseline=ROOT/'Saved/Backups/CurrentProject/protected.json'
if not baseline.exists():baseline=ROOT/'Saved/Backups/tier5-evolution-before/protected.json'
base=json.loads(baseline.read_text())
for name,value in base.items():
 if '/Content/Pigsty/Data/' in name or '/Content/SaveSeeds/' in name:assert sha(Path(name))==value,('data changed',name)
old=json.loads((ROOT/'Docs/Validation/lotus-material-v3/reused-assets.json').read_text())
for name,value in old.items():assert sha(ROOT/name)==value,('source or balance config changed',name)
saves=Path.home()/'Library/Application Support/Epic/PigstyPanic/Saved/SaveGames';before={str(f):sha(f) for f in saves.glob('*.sav')};backup=ROOT/'Saved/Backups/CurrentProject/LatestInstallSaves';backup.parent.mkdir(parents=True,exist_ok=True)
if backup.exists():shutil.rmtree(backup)
backup.mkdir()
for i,f in enumerate(before):shutil.copy2(f,backup/(str(i)+'-'+Path(f).name))
(backup/'save-hashes.json').write_text(json.dumps(before,indent=2)+'\n')
subprocess.run(['/usr/bin/codesign','--verify','--deep','--strict',str(SOURCE)],check=True);expected=manifest(SOURCE);temp=ROOT/'Build/PigstyPanic.installing.app';assert not temp.exists();shutil.copytree(SOURCE,temp,symlinks=True);assert manifest(temp)==expected
previous=ROOT/'Build/PreviousApps'/('PigstyPanic-before-tier5-evolution-'+time.strftime('%Y%m%d-%H%M%S')+'.app');previous.parent.mkdir(exist_ok=True)
if TARGET.exists():TARGET.rename(previous)
temp.rename(TARGET);subprocess.run(['/usr/bin/codesign','--verify','--deep','--strict',str(TARGET)],check=True)
after={str(f):sha(f) for f in saves.glob('*.sav')};assert before==after
result={'app':str(TARGET),'old_app_backup':str(previous),'exact_verified_bundle':manifest(TARGET)==expected,'signature_verified':True,'saves_unchanged':True,'save_hashes':after,'configured_save_slots':3,'tests':proofs,'zip_created':False,'time':time.strftime('%Y-%m-%d %H:%M:%S %z')};(OUT/'release.json').write_text(json.dumps(result,indent=2)+'\n');print(json.dumps({k:v for k,v in result.items() if k!='save_hashes'},indent=2))

from build_retention import prune_previous_apps
prune_previous_apps(ROOT,keep=1)
