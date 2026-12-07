#!/usr/bin/env python3
"""Bounded cleanup of generated build history; never deletes runtime Content or unique source art."""
from pathlib import Path
import argparse,hashlib,json,os,shutil,subprocess,time
ROOT=Path(__file__).resolve().parents[1];STAMP=time.strftime('%Y%m%d-%H%M%S');OUT=ROOT/'Docs/Workspace';OUT.mkdir(parents=True,exist_ok=True)
def digest(p):
 h=hashlib.sha256()
 with p.open('rb') as f:
  for b in iter(lambda:f.read(1024*1024),b''):h.update(b)
 return h.hexdigest()
def files(p):return [f for f in p.rglob('*') if f.is_file() and not f.is_symlink()] if p.is_dir() else [p]
def size(p):return sum(f.stat().st_size for f in files(p))
def remove(p):
 assert p!=ROOT and p.is_relative_to(ROOT) and not p.is_symlink(),p
 if p.is_dir():shutil.rmtree(p)
 elif p.exists():p.unlink()
def snapshot():
 current=ROOT/'Saved/Backups/CurrentProject';assert not current.exists();current.mkdir(parents=True)
 targets=['Config','Content','Source','Scripts','PigstyPanic.uproject','README.md','SourceArt/Incoming/bindings.json','SourceArt/assets.json','SourceArt/Handcrafted/Tier5Evolution/fitted-honey.json']
 targets += ['Plugins/PigstyGameplay/Source','Plugins/PigstyGameplay/Binaries','Plugins/PigstyGameplay/PigstyGameplay.uplugin']
 for name in targets:
  p=ROOT/name;q=current/name
  if p.is_dir():shutil.copytree(p,q,ignore=shutil.ignore_patterns('__pycache__','.DS_Store'))
  elif p.is_file():q.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(p,q)
 saves=Path.home()/'Library/Application Support/Epic/PigstyPanic/Saved/SaveGames'
 for label,folder in [('Player',saves),('Editor',ROOT/'Saved/SaveGames')]:
  for p in folder.glob('*.sav'):q=current/'SaveGames'/label/p.name;q.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(p,q)
 hashes={str(p.relative_to(current)):digest(p) for p in current.rglob('*') if p.is_file()};(current/'snapshot.json').write_text(json.dumps({'created':STAMP,'files':hashes,'canonical_asset_library':'SourceArt','playable_app':'Build/PigstyPanic.app','note':'Source art originals remain in the canonical library; this snapshot protects current project Content, code, config and saves.'},indent=2)+'\n')
 protected={str(p):digest(p) for p in (ROOT/'Content/Pigsty/Data').glob('*') if p.is_file()};protected.update({str(p):digest(p) for p in (ROOT/'Content/SaveSeeds').glob('*') if p.is_file()});(current/'protected.json').write_text(json.dumps(protected,indent=2)+'\n')
 return current
p=argparse.ArgumentParser();p.add_argument('--apply',action='store_true');args=p.parse_args()
app=ROOT/'Build/PigstyPanic.app';assert app.exists();old=sorted((ROOT/'Build/PreviousApps').glob('*.app'),key=lambda p:p.stat().st_mtime,reverse=True);keep=next((p for p in old if p.name.startswith('PigstyPanic-before-tier5-evolution-')),old[0] if old else None)
paths=[]
for q in (ROOT/'Build').iterdir():
 if q.is_dir() and q.name!='PreviousApps' and q.name!='PigstyPanic.app':paths.append(q)
for q in old:
 if q!=keep:paths.append(q)
for q in (ROOT/'Saved/Backups').iterdir():
 if q.name!='CurrentProject':paths.append(q)
for name in ['Saved/Cooked','Saved/StagedBuilds','Saved/Temp','Saved/Shaders','Saved/MaterialStats','Saved/MaterialStatsDebug','Saved/BalanceRuns','Intermediate','Plugins/PigstyGameplay/Intermediate','DerivedDataCache','SourceArt/Derived/.history']:
 q=ROOT/name
 if q.exists():paths.append(q)
for q in (ROOT/'SourceArt').rglob('*.blend1'):
 if q.with_suffix('.blend').exists():paths.append(q)
for q in ROOT.rglob('__pycache__'):
 if not any(k in q.parts for k in ['Build','Content','Binaries']):paths.append(q)
for q in ROOT.rglob('.DS_Store'):
 if not any(k in q.parts for k in ['Build','Content','Binaries']):paths.append(q)
# Remove nested entries from the reviewed deletion set.
unique=[]
for q in sorted(set(paths),key=lambda p:len(p.parts)):
 if not any(q.is_relative_to(r) for r in unique):unique.append(q)
rows=[{'path':str(q.relative_to(ROOT)),'bytes':size(q),'reason':'generated build/cache/obsolete backup or Blender auto-save'} for q in unique]
plan={'project':str(ROOT),'created':STAMP,'keep_app':str(app.relative_to(ROOT)),'keep_previous_app':str(keep.relative_to(ROOT)) if keep else None,'keep_project_recovery':'Saved/Backups/CurrentProject','delete':rows,'estimated_logical_bytes_removed':sum(r['bytes'] for r in rows),'applied':False}
(OUT/'cleanup-plan.json').write_text(json.dumps(plan,indent=2)+'\n');print(json.dumps({'delete_entries':len(rows),'estimated_GiB':round(plan['estimated_logical_bytes_removed']/2**30,2),'keep_previous_app':plan['keep_previous_app'],'apply':args.apply},indent=2),flush=True)
if not args.apply:raise SystemExit(0)
# Bind cleanup to hashes, so the user app, unique game assets and user saves survive byte-for-byte.
protected_dirs=['Content','Source','Plugins/PigstyGameplay/Source','SourceArt']
protected={str(f.relative_to(ROOT)):digest(f) for folder in protected_dirs for f in (ROOT/folder).rglob('*') if f.is_file() and not f.is_symlink() and f.suffix!='.blend1' and '.history' not in f.parts and f.name!='.DS_Store'}
app_hash=digest(app/'Contents/MacOS/PigstyPanic');saves=Path.home()/'Library/Application Support/Epic/PigstyPanic/Saved/SaveGames';save_hashes={str(f):digest(f) for f in saves.glob('*.sav')}
subprocess.run(['/usr/bin/codesign','--verify','--deep','--strict',str(app)],check=True)
if keep:subprocess.run(['/usr/bin/codesign','--verify','--deep','--strict',str(keep)],check=True)
recovery=snapshot();print('Verified recovery created: '+str(recovery.relative_to(ROOT)),flush=True)
for r in rows:remove(ROOT/r['path'])
assert all((ROOT/name).is_file() and digest(ROOT/name)==value for name,value in protected.items()),'Protected source changed'
assert digest(app/'Contents/MacOS/PigstyPanic')==app_hash
assert {str(f):digest(f) for f in saves.glob('*.sav')}==save_hashes
plan.update(applied=True,app_executable_sha256=app_hash,saves_unchanged=True,protected_files_unchanged=len(protected),recovery=str(recovery.relative_to(ROOT)))
(OUT/'cleanup-result.json').write_text(json.dumps(plan,indent=2)+'\n');print('Cleanup complete; protected sources, current app and user saves verified.',flush=True)
