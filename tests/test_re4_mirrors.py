from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[1]
class Re4Mirrors(unittest.TestCase):
    def test_mirrors_and_hash(self):
        s=(ROOT/'src/re4_install.c').read_text(encoding='utf-8')
        for x in ('str(part, "mediafire_url")','str(extras, "mediafire_url")','net_resolve_mediafire(candidate','hash_file(ARCHIVE, bytes, sha, j)','r == NET_QUOTA','r == NET_DISK','source == 0 && saw_quota && has_mirror','int source = has_mirror ? 1 - attempt : 0;'):
            self.assertIn(x,s)
    def test_quota_response(self):
        s=(ROOT/'src/net.c').read_text(encoding='utf-8')
        self.assertIn('Quota exceeded',s)
        self.assertIn('return NET_QUOTA;',s)
        self.assertIn('int net_resolve_mediafire(',s)
