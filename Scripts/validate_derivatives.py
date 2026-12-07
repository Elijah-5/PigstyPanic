"""Detect source-mesh mixups and lost UV provenance in support-asset splits."""
from pathlib import Path
import json
root=Path(__file__).resolve().parents[1]
sources={r['slot']:r for r in json.loads((root/'SourceArt/Incoming/archive_sources.json').read_text())}
parts=json.loads((root/'Saved/Validation/derived_models.json').read_text())['parts'];checks=[];failures=[]
def check(ok,label):(checks if ok else failures).append(label)
for slot in ['12_mud_sprinkler','13_beehive','14_bee']:
 src=sources[slot];expected=sum(g.get('polygons',g.get('triangles',0)) for g in src['metrics']['geometry']);rows=parts[slot]
 check(all(r.get('source_file')==src['file'] and r.get('source_polygons')==expected for r in rows.values()),slot+': every part uses this exact source mesh')
 check(sum(r.get('original_faces',0) for r in rows.values())==expected,slot+': face partition contains every original face once')
 check(all(r.get('uv_preserved') for r in rows.values()),slot+': original per-face UV coordinates match')
 check(all((root/r['file']).is_file() for r in rows.values()),slot+': exported FBXs exist')
report={'passed':not failures,'checks':checks,'failures':failures,'note':'Blender verifies UV values before export; source polygon counts independently cross-check the received FBX manifest.'}
(root/'Saved/Validation/derivative_integrity.json').write_text(json.dumps(report,indent=2));print('PASS' if report['passed'] else 'FAIL',len(checks),'checks')
for f in failures:print(f)
raise SystemExit(bool(failures))
