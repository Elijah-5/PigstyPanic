"""Install the verified local app, retain the previous app and leave saves untouched."""
from pathlib import Path
import hashlib,json,os,shutil,stat,subprocess,time
root=Path(__file__).resolve().parents[1];source=root/'Build/Mac/PigstyPanic.app';target=root/'Build/PigstyPanic.app';temporary=root/'Build/PigstyPanic.installing.app';out=root/'Docs/Validation/ui-clarity/final';out.mkdir(parents=True,exist_ok=True)
def sha(p):
 h=hashlib.sha256()
 with p.open('rb') as f:
  while True:
   b=f.read(1024*1024)
   if not b:break
   h.update(b)
 return h.hexdigest()
def manifest(base):
 result={}
 for p in sorted(base.rglob('*')):
  rel=p.relative_to(base).as_posix()
  if p.is_symlink():result[rel]={'link':os.readlink(p)}
  elif p.is_file():result[rel]={'sha256':sha(p),'mode':stat.S_IMODE(p.stat().st_mode)}
 return result
baseline=json.loads((root/'Saved/Backups/pre_ui_clarity_20261206/save_hashes.json').read_text());before={p:sha(Path(p)) for p in baseline}
assert before==baseline,'Save hashes changed since the original baseline; no save will be overwritten.'
reports=['packaged-inspect-ui-rules-L15','packaged-threat-rules-L15','packaged-inspect-ui-preview-L15','packaged-inspect-ui-layout-L15-1280x800','packaged-inspect-ui-layout-L15-2560x1600','packaged-frontend-fullscreen-input-L15']
for name in reports:
 proof=json.loads((root/'Saved/Validation'/(name+'.json')).read_text());assert proof['passed'],name
subprocess.run(['/usr/bin/codesign','--verify','--deep','--strict',str(source)],check=True)
assert not temporary.exists(),temporary
shutil.copytree(source,temporary,symlinks=True);expected=manifest(source);actual=manifest(temporary);assert expected==actual
previous=root/'Build/PreviousApps'/('PigstyPanic-before-ui-clarity-'+time.strftime('%Y%m%d-%H%M%S')+'.app');previous.parent.mkdir(parents=True,exist_ok=True)
if target.exists():target.rename(previous)
temporary.rename(target)
subprocess.run(['/usr/bin/codesign','--verify','--deep','--strict',str(target)],check=True)
after={p:sha(Path(p)) for p in baseline};assert after==before
report={'app':str(target),'previous_app':str(previous),'bundle_entries':len(actual),'copied_bundle_matches_tested_source':True,'strict_deep_signature_verified':True,'save_hashes_unchanged':True,'save_hashes':after,'zip_created':False,'queen5_targeting_m':16,'queen5_finisher_radius_m':1.8,'targeted_checks':sum(len(json.loads((root/'Saved/Validation'/(n+'.json')).read_text())['checks']) for n in reports),'reports':reports,'time':time.strftime('%Y-%m-%d %H:%M:%S %z')}
(out/'release.json').write_text(json.dumps(report,indent=2)+'\n');(out/'bundle-manifest.json').write_text(json.dumps(expected,indent=2)+'\n');print(json.dumps({k:v for k,v in report.items() if k!='save_hashes'},indent=2))
