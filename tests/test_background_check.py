from pathlib import Path
import hashlib,re,subprocess,sys,tempfile,unittest,zipfile
R=Path(__file__).resolve().parents[1]
class BackgroundCheck(unittest.TestCase):
 def test_fixture_matches_public_request(self):
  h=(R/'src/background_check.h').read_text()
  with tempfile.TemporaryDirectory() as temp:
   p=Path(temp)/'test.zip';subprocess.run([sys.executable,str(R/'tools/build_background_check.py'),str(p)],check=True,capture_output=True)
   self.assertIn(hashlib.sha256(p.read_bytes()).hexdigest(),h);self.assertIn(str(p.stat().st_size)+'LL',h)
   with zipfile.ZipFile(p) as z:
    self.assertIsNone(z.testzip());self.assertEqual(z.namelist(),['WolffsStoreDownloadTest/test.bin']);self.assertEqual(z.getinfo(z.namelist()[0]).file_size,8*1024*1024)
 def test_current_test_uses_normal_queue_and_main_icon(self):
  s=(R/'src/main.c').read_text(encoding='utf-8');f=s.split('static void livearea_check_begin(void){')[1].split('static int settings_rows')[0]
  self.assertIn('ws_background_check(&check,title,WS_BG_OWNER)',f);self.assertIn('jobs_add_background(&check,0,title)',f)
  self.assertNotIn('livearea-check136',f);self.assertIn('Testar download em segundo plano',s)
