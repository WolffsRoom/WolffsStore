"""Build the public, repeatable background-download fixture. No game files."""
from pathlib import Path
import random,zipfile,sys,hashlib
out=Path(sys.argv[1]);out.parent.mkdir(parents=True,exist_ok=True)
data=random.Random(20261221).randbytes(8*1024*1024)
info=zipfile.ZipInfo("WolffsStoreDownloadTest/test.bin",(2026,12,21,0,0,0))
# The published fixture was created on Windows. Pin its header on all hosts.
info.create_system=0
info.compress_type=zipfile.ZIP_STORED;info.external_attr=0o100644<<16
with zipfile.ZipFile(out,'w') as z:z.writestr(info,data)
print(hashlib.sha256(out.read_bytes()).hexdigest(),out.stat().st_size)
