"""Host harnesses for the actual sync and viewport scheduler implementations."""
from pathlib import Path
import sys

root = Path(__file__).resolve().parents[1]
out = root / 'build-host'
out.mkdir(exist_ok=True)
sync = (root / 'src/sync.c').read_text(encoding='utf-8')
sync = '\n'.join(line for line in sync.splitlines() if not line.startswith('#include <psp2/'))
(out / 'startup-sync.c').write_text((root / 'tests/startup_sync_prefix.c').read_text() + '\n' + sync + '\n' + (root / 'tests/startup_sync_suffix.c').read_text(), encoding='utf-8')

source = (root / 'src/main.c').read_text(encoding='utf-8')
def function(signature):
    start = source.index(signature)
    brace = source.index('{', start)
    depth = 1
    end = brace + 1
    while depth:
        depth += (source[end] == '{') - (source[end] == '}')
        end += 1
    return source[start:end]
body = function('static void prepare_visible_images(void)')
(out / 'startup-viewport.c').write_text((root / 'tests/startup_viewport_prefix.c').read_text() + '\n' + body + '\n' + (root / 'tests/startup_viewport_suffix.c').read_text(), encoding='utf-8')
