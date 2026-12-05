from pathlib import Path
import re
import unittest

ROOT = Path(__file__).resolve().parents[1]

class UpdateNotesTests(unittest.TestCase):
    def test_bilingual_re4_notes(self):
        code = (ROOT / 'src/main.c').read_text(encoding='utf-8')
        modal = code.split('static void draw_update_notes(void) {',1)[1].split('/* ================================================================ main */',1)[0]
        self.assertIn('details[4][220]', modal)
        self.assertIn('i < 4', modal)
        self.assertIn('RE4: dados em 7 partes com SHA-256.', modal)
        self.assertIn('RE4: 7-part data download with SHA-256.', modal)
        self.assertIn('Basic, Medium, High', modal)
        self.assertIn('restaurar as texturas originais', modal)
        self.assertIn('restore the original textures', modal)
        self.assertNotIn('YouTube on Vita description refreshed.', modal)
        self.assertNotIn('Novidades sem repetir o destaque principal.', modal)
