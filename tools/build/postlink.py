"""After the link: copy bass.dll, stamp the original link time and pdb signature."""
from pathlib import Path
import shutil
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[2]
dll = Path(sys.argv[1])
shutil.copyfile(ROOT / 'third-party' / 'bass' / 'bass.dll', dll.parent / 'bass.dll')
stamp = ROOT / 'tools' / 'pe-match' / 'stamp.py'
sys.exit(subprocess.run([sys.executable, str(stamp), str(dll)], cwd=ROOT / 'source').returncode)
