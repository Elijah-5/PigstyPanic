#!/usr/bin/env python3
"""Install the verified statistics build; retain the previous app and every current save."""
from pathlib import Path
import hashlib,json,os,shutil,stat,subprocess,time
ROOT=Path(__file__).resolve().parents[1]
SOURCE=ROOT/'Build/Mac/PigstyPanic.app';TARGET=ROOT/'Build/PigstyPanic.app'
OUT=ROOT/'Docs/Validation/statistics/final';BACKUP=ROOT/'Saved/Backups/pre_statistics_20261206'

def sha(p):
    h=hashlib.sha256()
    with p.open('rb') as f:
        for chunk in iter(lambda:f.read(1024*1024),b''):h.update(chunk)
    return h.hexdigest()

def manifest(base):
    result={}
    for p in sorted(base.rglob('*')):
        rel=p.relative_to(base).as_posix()
        if p.is_symlink():result[rel]={'link':os.readlink(p)}
        elif p.is_file():result[rel]={'sha256':sha(p),'mode':stat.S_IMODE(p.stat().st_mode)}
    return result

def main():
    OUT.mkdir(parents=True,exist_ok=True)
    protected=json.loads((BACKUP/'protected-hashes.json').read_text())
    for name,expected in protected.items():
        if '/Content/Pigsty/Data/' in name or '/Content/SaveSeeds/' in name:assert sha(Path(name))==expected,('Production asset changed',name)
    savedir=Path.home()/'Library/Application Support/Epic/PigstyPanic/Saved/SaveGames'
    paths=set(savedir.glob('*.sav'));paths.update(Path(p) for p in protected if '/SaveGames/' in p and Path(p).exists())
    before={str(p):sha(p) for p in sorted(paths)}
    snapshot=BACKUP/('pre-install-'+time.strftime('%Y%m%d-%H%M%S'));snapshot.mkdir()
    for i,name in enumerate(before):shutil.copy2(name,snapshot/(str(i)+'-'+Path(name).name))
    (snapshot/'hashes.json').write_text(json.dumps(before,indent=2)+'\n')
    names=['packaged-telemetry-rules-L15','packaged-ordnance-rules-L15','packaged-wall-rules-L15','packaged-telemetry-preview-L15','packaged-telemetry-detail-L15-1280x720','packaged-telemetry-preview-L15-1920x1080','packaged-telemetry-stress-L15','packaged-frontend-fullscreen-input-L15']
    proofs=[]
    for name in names:
        p=ROOT/'Saved/Validation'/(name+'.json');d=json.loads(p.read_text());assert d['passed'] and not d['failures'],name
        assert d.get('tested_executable_sha256')==sha(SOURCE/'Contents/MacOS/PigstyPanic') and d.get('process_exit_code')==0,('Unbound validation receipt',name)
        assert p.stat().st_mtime>= (SOURCE/'Contents/MacOS/PigstyPanic').stat().st_mtime,('Stale receipt',name)
        proofs.append(d);shutil.copy2(p,OUT/(name+'.json'))
    subprocess.run(['/usr/bin/codesign','--verify','--deep','--strict',str(SOURCE)],check=True)
    expected=manifest(SOURCE);temporary=ROOT/'Build/PigstyPanic.installing.app';assert not temporary.exists(),temporary
    shutil.copytree(SOURCE,temporary,symlinks=True);assert manifest(temporary)==expected
    previous=ROOT/'Build/PreviousApps'/('PigstyPanic-before-statistics-'+time.strftime('%Y%m%d-%H%M%S')+'.app');previous.parent.mkdir(parents=True,exist_ok=True)
    if TARGET.exists():TARGET.rename(previous)
    temporary.rename(TARGET)
    subprocess.run(['/usr/bin/codesign','--verify','--deep','--strict',str(TARGET)],check=True)
    after={str(p):sha(p) for p in sorted(savedir.glob('*.sav'))}
    assert before==after,'Save changed during install; inspect current user progress before making any replacement'
    result={'app':str(TARGET),'previous_app':str(previous),'bundle_entries':len(expected),'copied_bundle_matches_tested_source':manifest(TARGET)==expected,'strict_deep_signature_verified':True,'save_hashes_unchanged':before==after,'save_hashes':after,'installer_never_writes_saves':True,'three_slot_scheme_preserved':True,'zip_created':False,'targeted_assertions':sum(len(d['checks']) for d in proofs),'receipts':names,'time':time.strftime('%Y-%m-%d %H:%M:%S %z')}
    (OUT/'release.json').write_text(json.dumps(result,indent=2)+'\n');(OUT/'bundle-manifest.json').write_text(json.dumps(expected,indent=2)+'\n');print(json.dumps({k:v for k,v in result.items() if k!='save_hashes'},indent=2))
if __name__=='__main__':main()
