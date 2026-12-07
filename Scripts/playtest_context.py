"""Bind a playtest to its own map; never substitute the current layout for history."""
from pathlib import Path
import collections
import hashlib
import json
import statistics

ROOT = Path(__file__).resolve().parents[1]

def outcome(run):
    if run.get('end_reason') in ('won', 'lost', 'quit', 'in_progress'):
        return run['end_reason']
    phase = (run.get('timeline') or [{}])[-1].get('phase', '')
    return {'EPigstyPhase::Won': 'won', 'EPigstyPhase::Lost': 'lost'}.get(phase, 'unfinished')

def map_context(run):
    snapshot = run.get('map_snapshot')
    source = 'run_snapshot'
    if not snapshot:
        source = 'unresolved'
        index = json.loads((ROOT/'Config/Maps/history-index.json').read_text())
        for entry in index['versions']:
            if entry['balance_version'] != run.get('balance_version'):
                continue
            if any(run.get(k) != entry[k] for k in ('build_sha1',) if k in entry):
                continue
            if entry.get('stats_sha1') and entry['stats_sha1'] != run.get('balance_loaded_stats_sha1'):
                continue
            maps = json.loads((ROOT/'Config/Maps'/entry['layout']).read_text())['maps']
            i = run.get('map', -1)
            if 0 <= i < len(maps):
                snapshot, source = maps[i], 'version_archive'
            break
    fingerprint = run.get('map_hash')
    if snapshot and not fingerprint:
        fingerprint = 'legacy-' + hashlib.sha256(json.dumps(snapshot, sort_keys=True).encode()).hexdigest()[:20]
    return dict(map_source=source, map_hash=fingerprint,
                map_revision=(snapshot or {}).get('revision', 'unknown'),
                map_snapshot=snapshot, end_reason=outcome(run))

def wave_diagnostics(run, path):
    failures = collections.defaultdict(collections.Counter)
    core_hits = collections.defaultdict(float)
    events = path.parent/'events.jsonl'
    if events.exists():
        for line in events.open():
            if not line.strip():
                continue
            e = json.loads(line)
            if e['type'] == 'action_rejected':
                failures[e['wave']][e['reason']] += 1
            elif e['type'] == 'core_hit':
                core_hits[e['wave']] += e['actual']
    previous_hp = (run.get('timeline') or [{}])[0].get('sty_health', 400)
    rows = []
    for w in run.get('waves', []):
        samples = [x for x in run.get('timeline', []) if x['wave'] == w['wave'] and x['phase'] == 'EPigstyPhase::WaveActive']
        last_time = max((x['battle_time'] for x in samples), default=0)
        last_ten = [x for x in samples if x['battle_time'] >= last_time-10]
        rows.append(dict(sty_loss=max(0, previous_hp-w['sty_health']),
                         pressure_peak=max((x['pressure'] for x in samples), default=0),
                         pressure_mean=statistics.mean(x['pressure'] for x in samples) if samples else 0,
                         bank_last10_median=statistics.median(x['corn'] for x in last_ten) if last_ten else w['corn'],
                         rejected_actions=dict(failures[w['wave']]),
                         selected_upgrade_blockers=dict(collections.Counter(x['selected_upgrade_blocker'] for x in samples if 'selected_upgrade_blocker' in x)),
                         core_hit_damage=core_hits[w['wave']],
                         action_telemetry_available=run.get('telemetry_revision') == 'core-defense-1'))
        previous_hp = w['sty_health']
    return rows
