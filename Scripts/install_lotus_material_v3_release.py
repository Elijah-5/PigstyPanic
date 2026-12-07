#!/usr/bin/env python3
"""Atomically replace the existing playable app, retaining its backup and all saves."""
from pathlib import Path
import hashlib,json,os,shutil,stat,subprocess,time
ROOT=Path(__file__).resolve().parents[1];SOURCE=ROOT/'Build/BalanceCandidate/PigstyPanic.app';TARGET=ROOT/'Build/PigstyPanic.app';OUT=ROOT/'Docs/Validation/lotus-material-v3';OUT.mkdir(parents=True,exist_ok=True)
def sha(p):
 h=hashlib.sha256()
 with p.open('rb') as f:
  for b in iter(lambda:f.read(1024*1024),b''):h.update(b)
 return h.hexdigest()
def manifest(p):return {str(f.relative_to(p)):os.readlink(f) if f.is_symlink() else sha(f) for f in p.rglob('*') if f.is_file() or f.is_symlink()}
proofs=['healing-storage-rules-packaged','healing-storage-preview-packaged-1600x1000','handcrafted-preview-packaged-1600x1000']
for n in proofs:
 d=json.loads((ROOT/'Saved/Validation/map-strength'/(n+'.json')).read_text());assert d['passed'] and not d['failures'],n;assert d.get('tested_executable_sha256')==sha(SOURCE/'Contents/MacOS/PigstyPanic'),('stale or unbound receipt',n)
# Native render may otherwise pass while silently using the default grey material.
render_log=Path('/private/tmp/pigsty-panic-ue52/healing-storage-preview-packaged-1600x1000.log').read_text(errors='replace')
assert 'Failed to compile Material' not in render_log,'A material failed native Metal compilation'
asset_check=json.loads((ROOT/'Saved/Validation/lotus-material-v3/asset-check.json').read_text());assert asset_check['identical_positions_and_uv0'] and asset_check['derived_triangles']==1800
assert asset_check['minimum_glass_vertex_z']>=17.5 and len(asset_check['fixed_opaque_materials'])==4
original=json.loads((OUT/'reused-assets.json').read_text())
for f,h in original.items():assert sha(ROOT/f)==h,('original asset changed',f)
base=json.loads((ROOT/'Saved/Backups/lotus-material-v3-before/protected.json').read_text())
for f,h in base.items():
 if '/Content/Pigsty/Data/' in f or '/Content/SaveSeeds/' in f:assert sha(Path(f))==h,('protected content changed',f)
saves=Path.home()/'Library/Application Support/Epic/PigstyPanic/Saved/SaveGames';before={str(f):sha(f) for f in saves.glob('*.sav')};backup=ROOT/'Saved/Backups/lotus-material-v3-before'/('install-'+time.strftime('%Y%m%d-%H%M%S'));backup.mkdir()
for i,f in enumerate(before):shutil.copy2(f,backup/(str(i)+'-'+Path(f).name))
(backup/'save-hashes.json').write_text(json.dumps(before,indent=2)+'\n')
subprocess.run(['/usr/bin/codesign','--verify','--deep','--strict',str(SOURCE)],check=True);expected=manifest(SOURCE);temp=ROOT/'Build/PigstyPanic.installing.app';assert not temp.exists();shutil.copytree(SOURCE,temp,symlinks=True);assert manifest(temp)==expected
previous=ROOT/'Build/PreviousApps'/('PigstyPanic-before-lotus-material-v3-'+time.strftime('%Y%m%d-%H%M%S')+'.app');previous.parent.mkdir(exist_ok=True)
if TARGET.exists():TARGET.rename(previous)
temp.rename(TARGET);subprocess.run(['/usr/bin/codesign','--verify','--deep','--strict',str(TARGET)],check=True)
after={str(f):sha(f) for f in saves.glob('*.sav')};assert before==after,'User saves changed during installation; installer never writes them'
result={'app':str(TARGET),'old_app_backup':str(previous),'exact_verified_bundle':manifest(TARGET)==expected,'signature_verified':True,'saves_unchanged':before==after,'save_hashes':after,'configured_save_slots':3,'existing_save_files_preserved':len(after),'zip_created':False,'tests':proofs,'time':time.strftime('%Y-%m-%d %H:%M:%S %z')};(OUT/'release.json').write_text(json.dumps(result,indent=2)+'\n');print(json.dumps({k:v for k,v in result.items() if k!='save_hashes'},indent=2))
