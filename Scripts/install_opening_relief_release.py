#!/usr/bin/env python3
"""Install the verified opening update, keeping one rollback app and all saves."""
from pathlib import Path
import hashlib
import json
import os
import shutil
import subprocess
import time
from build_retention import prune_previous_apps

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / 'Docs/Validation/opening-relief'
SOURCE = ROOT / 'Build/BalanceCandidate/PigstyPanic.app'
TARGET = ROOT / 'Build/PigstyPanic.app'

def sha(path):
    h = hashlib.sha256()
    with path.open('rb') as f:
        for block in iter(lambda: f.read(1024 * 1024), b''):
            h.update(block)
    return h.hexdigest()

def manifest(path):
    return {str(p.relative_to(path)): os.readlink(p) if p.is_symlink() else sha(p)
            for p in path.rglob('*') if p.is_file() or p.is_symlink()}

baseline = json.loads((OUT / 'baseline.json').read_text())
config = json.loads((ROOT / 'Config/Balance/candidate-v2.json').read_text())
assert config['stages'] == baseline['tower_stages'], 'Tower stats or prices changed'
assert config['version'] == 'candidate-v4-opening-relief-1'
for name, digest in baseline['protected'].items():
    assert sha(ROOT / name) == digest, ('Existing art or content changed', name)
bundled = SOURCE / 'Contents/UE/PigstyPanic/Config/Balance/candidate-v2.json'
assert sha(bundled) == sha(ROOT / 'Config/Balance/candidate-v2.json')
proofs = ['opening-relief-basic-packaged', 'core-defense-basic-packaged']
for name in proofs:
    p = ROOT / 'Saved/Validation/map-strength' / (name + '.json')
    proof = json.loads(p.read_text())
    assert proof['passed'] and not proof['failures'], name
    assert proof.get('tested_executable_sha256') == sha(SOURCE / 'Contents/MacOS/PigstyPanic'), name
    shutil.copy2(p, OUT / p.name)
startup = Path('/private/tmp/pigsty-panic-ue52/package-startup.log').read_text(errors='replace')
assert 'Failed to compile Material' not in startup and 'Missing global shader' not in startup
subprocess.run(['/usr/bin/codesign', '--verify', '--deep', '--strict', str(SOURCE)], check=True)
saves = Path.home() / 'Library/Application Support/Epic/PigstyPanic/Saved/SaveGames'
before = {str(p): sha(p) for p in saves.glob('*.sav')}
backup = ROOT / 'Saved/Backups/CurrentProject/LatestInstallSaves'
if backup.exists():
    shutil.rmtree(backup)
backup.mkdir(parents=True)
for i, p in enumerate(before):
    shutil.copy2(p, backup / (str(i) + '-' + Path(p).name))
(backup / 'save-hashes.json').write_text(json.dumps(before, indent=2) + '\n')
expected = manifest(SOURCE)
temp = ROOT / 'Build/PigstyPanic.installing.app'
assert not temp.exists()
shutil.copytree(SOURCE, temp, symlinks=True)
assert manifest(temp) == expected
previous = ROOT / 'Build/PreviousApps' / ('PigstyPanic-before-opening-relief-' + time.strftime('%Y%m%d-%H%M%S') + '.app')
previous.parent.mkdir(exist_ok=True)
TARGET.rename(previous)
try:
    temp.rename(TARGET)
except Exception:
    previous.rename(TARGET)
    raise
subprocess.run(['/usr/bin/codesign', '--verify', '--deep', '--strict', str(TARGET)], check=True)
after = {str(p): sha(p) for p in saves.glob('*.sav')}
assert before == after, 'Player saves changed during installation'
assert manifest(TARGET) == expected
result = dict(app=str(TARGET), old_app_backup=str(previous), version=config['version'],
              exact_verified_bundle=True, signature_verified=True, saves_unchanged=True,
              configured_save_slots=3, save_hashes=after, tests=proofs,
              tower_stats_unchanged=True, existing_art_unchanged=True, zip_created=False,
              time=time.strftime('%Y-%m-%d %H:%M:%S %z'))
(OUT / 'release.json').write_text(json.dumps(result, indent=2) + '\n')
prune_previous_apps(ROOT, keep=1)
print(json.dumps({k:v for k,v in result.items() if k != 'save_hashes'}, indent=2))
