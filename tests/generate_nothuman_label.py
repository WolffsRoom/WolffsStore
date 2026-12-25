from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]
s=(root/'src/main.c').read_text(encoding='utf-8')
a=s.index('static const char *job_file_label(');b=s.index('\nstatic const char *job_texture_level',a)
Path(sys.argv[1]).write_text((root/'tests/nothuman_label_prefix.c').read_text()+s[a:b]+(root/'tests/nothuman_label_suffix.c').read_text())
