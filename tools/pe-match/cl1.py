"""Compile one saco source with the project's Release DL flags and write an asm listing.

    python tools/pe-match/cl1.py net/labelpool.cpp [OUTDIR]

Writes OUTDIR/<name>.obj and OUTDIR/<name>.cod (/FAcs); default OUTDIR is build/cl1.
"""
from pathlib import Path
import subprocess
import sys

sys.path.insert(0, str(Path(__file__).parent))
import link_order as lo  # noqa: E402

ROOT = lo.ROOT
SAMPLE = ('/Og /Ob1 /Oi /Ot /Oy /I "." /I "..\\third-party\\RakNet\\Include" /I "..\\third-party\\bass" '
          '/I "..\\third-party\\detours" /I "..\\third-party\\dxut" /I "..\\third-party\\curl\\include" '
          '/I "..\\third-party\\zlib" /I "..\\third-party\\lzma\\C" /I "..\\third-party\\ttmath\\ttmath" '
          '/I "C:\\Program Files (x86)\\Microsoft DirectX 9.0 SDK (April 2005)\\Include" '
          '/D "WIN32" /D "NDEBUG" /D "_WINDOWS" /D "_USRDLL" /D "STRSAFE_NO_DEPRECATE" /D "DL_BUILD" /D "MATCHING" /D "_WINDLL" '
          '/GF /EHsc /MT /Zp1 /Gy /W3 /c /FI "dxstdafx.h" /nologo')

src = sys.argv[1]
out = Path(sys.argv[2]) if len(sys.argv) > 2 else ROOT / 'build' / 'cl1'
out.mkdir(parents=True, exist_ok=True)
env = lo.vs_env()
cmd = f'cl.exe {SAMPLE} /FAcs /Fa"{out}\\\\" /Fo"{out}\\\\" "{src}"'
r = subprocess.run(cmd, cwd=ROOT / 'source', env=env, shell=True, capture_output=True, text=True, errors='replace')
sys.stdout.write(r.stdout + r.stderr)
sys.exit(r.returncode)
