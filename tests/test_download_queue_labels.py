from pathlib import Path
import unittest
ROOT = Path(__file__).resolve().parents[1]
class QueueLabels(unittest.TestCase):
    def test_types_and_layout(self):
        code=(ROOT/'src/main.c').read_text(encoding='utf-8')
        labels=code.split('static const char *job_file_label',1)[1].split('static void build_dls',1)[0]
        for t in ('Arquivo: VPK','Arquivo: Dados','Arquivo: Mods/Complemento','File: VPK','File: Data','File: Mods/Add-on','JK_SELF','j->re4_mode != 2','j->re4_mode != 3','Textures-4-Complete.zip'):
            self.assertIn(t,labels)
        row=code.split('static void build_dls(void) {',1)[1].split('/* o que já foi instalado',1)[0]
        for t in ('job_file_label(j)','job_texture_level(j)','body(keep(label), 48, y + 44 + extra, C_MUTED)','y + 76 + extra','float rh = 140 + extra'):
            self.assertIn(t,row)
