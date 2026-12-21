from pathlib import Path
import hashlib,json,unittest
R=Path(__file__).resolve().parents[1]
class MusicPack(unittest.TestCase):
 def test_pack_integrity_and_memory_budget(self):
  m=json.loads((R/'data/music/manifest.json').read_text());self.assertEqual((m['sample_rate'],m['channels'],m['format']),(24000,1,'s16le'))
  self.assertEqual(set(m['tracks']),{'morning','afternoon','night','dawn','darkness'})
  total=0
  for name,t in m['tracks'].items():
   data=(R/'data/music'/f'{name}.pcm').read_bytes();self.assertEqual(len(data),t['frames']*2);self.assertEqual(hashlib.sha256(data).hexdigest(),t['sha256']);total+=len(data)
  self.assertLess(total,10*1024*1024)
 def test_original_synth_unchanged(self):
  a=(R/'src/audio.c').read_text(encoding='utf-8');a=a[a.index('static float mtof'):a.index('/* Background OST')]
  self.assertEqual(hashlib.sha256(a.encode()).hexdigest(),'547baf3a93fd9b4243bda25839810fe7b0f157dd66b88b15c5ceb2f1b3f26457')
