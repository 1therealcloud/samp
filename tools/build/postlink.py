"""Post-build steps of saco (same as the vcproj): copy bass.dll, reorder imports, stamp."""
from pathlib import Path
import shutil
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[2]
dll = Path(sys.argv[1])
shutil.copyfile(ROOT / 'third-party' / 'bass' / 'bass.dll', dll.parent / 'bass.dll')
pm = ROOT / 'tools' / 'pe-match'
for cmd in ([sys.executable, str(pm / 'reorder_imports.py'), str(dll), 'imports.json'],
            [sys.executable, str(pm / 'stamp.py'), str(dll)]):
    r = subprocess.run(cmd, cwd=ROOT / 'source')
    if r.returncode:
        sys.exit(r.returncode)
