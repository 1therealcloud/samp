"""Search the original .text for every COMDAT function of the given objects.

    python tools/pe-match/objfind.py OBJ... [--min N] [--list FILE] [-v]

Independent of the catalog: each function's bytes, with its relocation fields
as wildcards, are looked up in the original image. A function counts as found
when the pattern occurs at least once. Functions shorter than --min bytes
(default 16) are skipped as ambiguous.
"""
from pathlib import Path
import argparse
import collections
import re
import struct
import sys

sys.path.insert(0, str(Path(__file__).parent))
import funcdiff as fd  # noqa: E402
import link_order as lo  # noqa: E402
import objmatch as om  # noqa: E402


def text_section(img):
    d = img.data
    e = struct.unpack_from('<I', d, 0x3c)[0]
    oh = struct.unpack_from('<H', d, e + 20)[0]
    name, vs, va, rs, ra = struct.unpack_from('<8sIIII', d, e + 24 + oh)
    return va, d[ra:ra + min(vs, rs)]


def pattern(body, fields):
    n = len(om.strip(body))
    wild = set()
    for f in fields:
        wild.update(range(f, f + 4))
    out = []
    for i in range(n):
        out.append(b'.' if i in wild else re.escape(body[i:i + 1]))
    return re.compile(b''.join(out), re.S), n


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('objs', nargs='+')
    ap.add_argument('--min', type=int, default=16)
    ap.add_argument('--list')
    ap.add_argument('-v', action='store_true')
    a = ap.parse_args()
    va, text = text_section(fd.Image(fd.REFERENCE))
    per = collections.defaultdict(lambda: [0, 0, 0, 0])
    lines = []
    seen = set()
    import glob
    objs = [g for o in a.objs for g in (sorted(glob.glob(o)) or [o])]
    for o in objs:
        funcs = om.coff_functions(o)
        und = lo.undecorate(funcs)
        name = Path(o).name
        for sym, (body, fields) in funcs.items():
            if sym in seen:
                continue
            seen.add(sym)
            pat, n = pattern(body, fields)
            if n < a.min:
                continue
            m = pat.search(text)
            p = per[name]
            p[1] += 1
            p[3] += n
            if m:
                p[0] += 1
                p[2] += n
            lines.append(f"{(va + m.start()) if m else 0:#08x}\t{'=' if m else 'x'}\t{n}\t{name}\t{und.get(sym, sym)[:120]}")
    if a.v:
        for k in sorted(per):
            p = per[k]
            print(f'{k:34} {p[0]:4}/{p[1]:<4} bytes {p[2]}/{p[3]}')
    t = [sum(p[i] for p in per.values()) for i in range(4)]
    print(f'found: {t[0]}/{t[1]} functions, {t[2]}/{t[3]} bytes ({100 * t[2] / max(t[3], 1):.1f}%)')
    if a.list:
        Path(a.list).write_text('\n'.join(sorted(lines)) + '\n', encoding='utf-8')


if __name__ == '__main__':
    main()
