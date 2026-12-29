from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]
source=(root/'src/jobs.c').read_text()
start=source.index('static void submit_nh_file(')
end=source.index('\n#endif',start)
Path(sys.argv[1]).write_text((root/'tests/nothuman_jobs_prefix.c').read_text()+source[start:end]+(root/'tests/nothuman_jobs_suffix.c').read_text())
