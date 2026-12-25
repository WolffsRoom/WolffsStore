from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]
s=(root/'src/main.c').read_text(encoding='utf-8')
a=s.index('static void close_data_choice(int accept) {');b=s.index('\nstatic void close_translation_confirm',a)
Path(sys.argv[1]).write_text((root/'tests/nothuman_confirm_prefix.c').read_text()+s[a:b]+(root/'tests/nothuman_confirm_suffix.c').read_text())
