from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[1]

class Re4TextureStatus(unittest.TestCase):
    def test_file_detection_overrides_registry(self):
        code=(ROOT/'src/main.c').read_text(encoding='utf-8')
        status=code.split('static void dl_status(',1)[1].split('/* plugin rePatch',1)[0]
        self.assertIn('s->installed = re4_texture_installed(texture_level);',status)
        self.assertLess(status.index('re4_texture_installed(texture_level)'),status.index('if (d->type == DL_VPK)'))
        detector=code.split('static int re4_texture_installed(',1)[1].split('/* Estado de um download:',1)[0]
        for value in ('hd.pak','hd.pak.sum','manifest.tsv','re4_texture_size_match','SHA256(','re4_texture_matches','re4_original_active','re4-backup'):
            self.assertIn(value,detector)
        self.assertIn('fs_read(sum, &size)',detector)
        self.assertNotIn('fs_read(pak',detector)
    def test_active_texture_label(self):
        code=(ROOT/'src/main.c').read_text(encoding='utf-8')
        for value in ('Instalado / Ativo','Installed / Active','Reinstalar texturas','Reinstall textures','texture_level == 0 && st.installed'):
            self.assertIn(value,code)
