"""Install the locally verified ordnance revision and preserve user saves and previous app."""
from pathlib import Path
import hashlib,json,os,shutil,stat,subprocess,time
root=Path(__file__).resolve().parents[1];source=root/'Build/Mac/PigstyPanic.app';target=root/'Build/PigstyPanic.app';temporary=root/'Build/PigstyPanic.installing.app';out=root/'Docs/Validation/ordnance/final';out.mkdir(parents=True,exist_ok=True)
def sha(p):
 h=hashlib.sha256()
 with p.open('rb') as f:
  for b in iter(lambda:f.read(1024*1024),b''):h.update(b)
 return h.hexdigest()
def manifest(base):
 result={}
 for p in sorted(base.rglob('*')):
  rel=p.relative_to(base).as_posix()
  if p.is_symlink():result[rel]={'link':os.readlink(p)}
  elif p.is_file():result[rel]={'sha256':sha(p),'mode':stat.S_IMODE(p.stat().st_mode)}
 return result
baseline=json.loads((root/'Saved/Backups/pre_ordnance_20261206/save_hashes.json').read_text());paths=set(baseline);paths.update(str(p) for p in (Path.home()/'Library/Application Support/Epic/PigstyPanic/Saved/SaveGames').glob('*.sav'));before={p:sha(Path(p)) for p in sorted(paths) if Path(p).exists()};changed_since_start=before!=baseline
snapshot=root/'Saved/Backups/pre_ordnance_20261206'/('pre-install-'+time.strftime('%Y%m%d-%H%M%S'));snapshot.mkdir(parents=True,exist_ok=True)
for i,p in enumerate(before):shutil.copy2(p,snapshot/(str(i)+'-'+Path(p).name))
(snapshot/'hashes.json').write_text(json.dumps(before,indent=2)+'\n')
reports=['packaged-ordnance-rules-L15','packaged-wall-rules-L15','packaged-ordnance-preview-L15']
for name in reports:
 proof=json.loads((root/'Saved/Validation'/(name+'.json')).read_text());assert proof['passed'],name
subprocess.run(['/usr/bin/codesign','--verify','--deep','--strict',str(source)],check=True);assert not temporary.exists(),temporary
shutil.copytree(source,temporary,symlinks=True);expected=manifest(source);assert expected==manifest(temporary)
previous=root/'Build/PreviousApps'/('PigstyPanic-before-ordnance-'+time.strftime('%Y%m%d-%H%M%S')+'.app');previous.parent.mkdir(parents=True,exist_ok=True)
if target.exists():target.rename(previous)
temporary.rename(target);subprocess.run(['/usr/bin/codesign','--verify','--deep','--strict',str(target)],check=True)
after={p:sha(Path(p)) for p in before}
report={'app':str(target),'previous_app':str(previous),'bundle_entries':len(expected),'copied_bundle_matches_tested_source':True,'strict_deep_signature_verified':True,'save_hashes_unchanged':after==before,'save_hashes':after,'user_progress_changed_since_task_start':changed_since_start,'installer_never_writes_save_files':True,'zip_created':False,'targeted_checks':sum(len(json.loads((root/'Saved/Validation'/(n+'.json')).read_text())['checks']) for n in reports),'reports':reports,'time':time.strftime('%Y-%m-%d %H:%M:%S %z')}
(out/'release.json').write_text(json.dumps(report,indent=2)+'\n');(out/'bundle-manifest.json').write_text(json.dumps(expected,indent=2)+'\n');print(json.dumps({k:v for k,v in report.items() if k!='save_hashes'},indent=2))
