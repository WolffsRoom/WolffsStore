from pathlib import Path
import unittest
ROOT = Path(__file__).resolve().parents[1]

class UpdateNotesTests(unittest.TestCase):
    def test_bilingual_texture_status_notes(self):
        code = (ROOT / 'src/main.c').read_text(encoding='utf-8')
        modal = code.split('static void draw_update_notes(void) {',1)[1].split('/* ================================================================ main */',1)[0]
        self.assertIn('details[3][220]', modal)
        self.assertIn('i < 3', modal)
        self.assertIn('RE4: reconhecimento das texturas', modal)
        self.assertIn('RE4: installed texture detection fixed', modal)
        self.assertIn('Somente o pacote ativo', modal)
        self.assertIn('Only the active texture pack', modal)
        self.assertNotIn('RE4: 7-part data download', modal)
