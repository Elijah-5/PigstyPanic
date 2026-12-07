import copy,json,unittest
from pathlib import Path
from playtest_context import map_context,outcome,ROOT

class PlaytestContextTests(unittest.TestCase):
 def test_old_run_uses_old_geometry(self):
  run={'balance_version':'candidate-v3-growth-cooperation-1','balance_loaded_stats_sha1':'9EAEF582BDA461E7B99E6736E9FD6D58EA19EF6E','map':3}
  c=map_context(run);self.assertEqual(c['map_source'],'version_archive');self.assertEqual(c['map_snapshot']['routes'][0]['corners'][0],{'x':3,'y':16})
 def test_unknown_build_never_borrows_current_map(self):
  c=map_context({'balance_version':'candidate-v3-growth-cooperation-1','balance_loaded_stats_sha1':'different','map':3});self.assertIsNone(c['map_snapshot']);self.assertEqual(c['map_source'],'unresolved')
 def test_embedded_snapshot_has_priority(self):
  c=map_context({'balance_version':'candidate-v3-growth-cooperation-1','map':3,'map_hash':'saved-map','map_snapshot':{'revision':'my-run','routes':[]}});self.assertEqual(c['map_revision'],'my-run');self.assertEqual(c['map_hash'],'saved-map')
 def test_legacy_unfinished_is_not_a_defeat(self):
  self.assertEqual(outcome({'timeline':[{'phase':'EPigstyPhase::WaveActive'}]}),'unfinished')
 def test_explicit_quit_is_not_a_defeat(self):
  self.assertEqual(outcome({'end_reason':'quit','timeline':[{'phase':'EPigstyPhase::WaveActive'}]}),'quit')
 def test_current_layout_never_replaces_an_embedded_copy(self):
  archived={'revision':'saved','routes':[{'corners':[{'x':1,'y':2}]}]};r={'map_snapshot':copy.deepcopy(archived)};c=map_context(r);current=json.loads((ROOT/'Config/Maps/strategy-layouts.json').read_text());self.assertNotEqual(c['map_snapshot']['routes'],current['maps'][0]['routes']);self.assertEqual(c['map_snapshot'],archived)
if __name__=='__main__':unittest.main()
