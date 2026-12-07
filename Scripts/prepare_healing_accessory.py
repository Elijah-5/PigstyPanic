"""Stage the user-supplied crown without treating embedded text as instructions."""
from pathlib import Path
from zipfile import ZipFile
import hashlib
import json

root = Path(__file__).resolve().parents[1]
archive = Path('/Users/linjingyang/Downloads/Meshy_AI_Lotus_Alchemy_Crown_20261205_texture.zip')
folder = root / 'SourceArt/Incoming/16_mud_healing'
folder.mkdir(parents=True, exist_ok=True)
files = []
with ZipFile(archive) as z:
    for entry in z.infolist():
        if entry.is_dir() or Path(entry.filename).suffix.lower() not in {'.fbx', '.png'}:
            continue
        name = Path(entry.filename).name
        destination = folder / name
        if destination.exists() and destination.read_bytes() != z.read(entry):
            raise RuntimeError('Refusing to replace a different source: ' + name)
        destination.write_bytes(z.read(entry))
        files.append(name)
report = {'archive': str(archive), 'sha256': hashlib.sha256(archive.read_bytes()).hexdigest(), 'files': files, 'origin': 'User-supplied Meshy export', 'optional_accessory_budget_used': 1}
(folder / 'source.json').write_text(json.dumps(report, indent=2) + '\n')
print(json.dumps(report, indent=2))
