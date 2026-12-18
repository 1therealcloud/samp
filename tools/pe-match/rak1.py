"""Recompile RakNet sources with the original flags and search the original for their functions.

    python tools/pe-match/rak1.py OUTDIR [FILE.cpp ...]

FILE names are relative to third-party/RakNet/Source; with none, all are built.
Flags are those of third-party/RakNet.vcproj (Release) as the original used
them: /O2 /Ob1 /Oi /GF /Gy, no /GS.
"""
from pathlib import Path
import subprocess
import sys

sys.path.insert(0, str(Path(__file__).parent))
import link_order as lo  # noqa: E402

FLAGS = '/O2 /Ob1 /Oi /GF /EHsc /MT /Zp1 /Gy /W0 /D WIN32 /D NDEBUG /D _LIB'
import os
FLAGS += os.environ.get("RAKFLAGS", "")
if os.environ.get("RAKFLAGSALL"):  # replace the whole flag set (flag sweeps)
    FLAGS = os.environ["RAKFLAGSALL"] + os.environ.get("RAKFLAGS", "")
if os.environ.get("RAKNOZP1"):  # the server RakNet is built with default packing
    FLAGS = FLAGS.replace(" /Zp1", "")
RAK = lo.ROOT / 'third-party' / 'RakNet'

out = Path(sys.argv[1])
out.mkdir(parents=True, exist_ok=True)
names = sys.argv[2:] or [p.name for p in sorted((RAK / 'Source').glob('*.cpp'))]
cmd = (f'cl.exe /nologo /c {FLAGS} /I "{RAK / "Include"}" /Fo"{out}\\\\" '
       + ' '.join(f'"{RAK / "Source" / n}"' for n in names))
r = subprocess.run(cmd, env=lo.vs_env(), shell=True, capture_output=True, text=True, errors='replace')
bad = [l for l in (r.stdout + r.stderr).splitlines() if 'error' in l]
if bad:
    print('\n'.join(bad[:20]))
    sys.exit(1)
objs = [str(p) for p in sorted(out.glob('*.obj'))]
subprocess.run([sys.executable, str(Path(__file__).with_name('objfind.py')), *objs, '-v', '--list', str(out / 'find.tsv')])
