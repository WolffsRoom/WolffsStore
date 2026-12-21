from pathlib import Path
import sys
r=Path(__file__).resolve().parents[1];s=(r/'src/jobs.c').read_text(encoding='utf-8')
a=s.index('int jobs_add_beta_mode(');b=s.index('\n#endif',a)
Path(sys.argv[1]).write_text((r/'tests/beta_jobs_prefix.c').read_text()+s[a:b]+(r/'tests/beta_jobs_suffix.c').read_text())
