"""Compile RakNet sources with given cl flags into a scratch dir and match against the original.

    python tools/pe-match/rakvariant.py OUTDIR "<cl flags>" [SOURCEDIR]
"""
from pathlib import Path
import subprocess
import sys

sys.path.insert(0, str(Path(__file__).parent))
import link_order as lo  # noqa: E402

out = Path(sys.argv[1])
flags = sys.argv[2]
src = Path(sys.argv[3]) if len(sys.argv) > 3 else lo.ROOT / 'third-party' / 'RakNet' / 'Source'
out.mkdir(parents=True, exist_ok=True)
inc = src.parent / 'Include'
files = sorted(str(p) for p in src.glob('*.cpp'))
cmd = (f'cl.exe /nologo /c {flags} /I "{inc}" /D WIN32 /D NDEBUG /W0 /Fo"{out}\\\\" '
       + ' '.join(f'"{f}"' for f in files))
r = subprocess.run(cmd, cwd=lo.ROOT / 'source', env=lo.vs_env(), shell=True, capture_output=True, text=True, errors='replace')
errs = [l for l in (r.stdout + r.stderr).splitlines() if ' error ' in l]
print('\n'.join(errs[:10]))
objs = sorted(str(p) for p in out.glob('*.obj'))
r = subprocess.run([sys.executable, str(Path(__file__).with_name('objmatch.py')), *objs, '--list', str(out / 'match.tsv')],
                   capture_output=True, text=True)
print(r.stdout.strip(), r.stderr.strip()[-500:])
