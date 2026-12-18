"""Compare per-TU RakNet constant copies in .data between the original and a build.

RakNet's NetworkTypes.h defines `const PlayerID UNASSIGNED_PLAYER_ID` and
`const NetworkID UNASSIGNED_NETWORK_ID` (types with constructors), so every
translation unit including RakNet headers emits a 16-byte copy into .data
before its own globals. .data follows link order, so the count of copies
between two known globals tells how many objects in that gap include RakNet.

Known globals: `// 0x........` RVA comments before definitions in source/*.cpp,
located in our build by name through the map.

    python tools/pe-match/datacopies.py [our.dll our.map]
"""
from pathlib import Path
import re
import sys
import pefile

ROOT = Path(__file__).resolve().parents[2]
REF = ROOT.parents[1] / 'references' / 'samp.dll'
OURS = ROOT / 'build' / 'binaries' / 'Release DL ordered'
PATTERN = re.compile(re.escape(b'\xff\xff\xff\xff\xff\xff\x00\x00\xff\xff\xff\xff\xff\xff\xff\xff'))


def known_globals():
    out = []
    for cpp in (ROOT / 'source').rglob('*.cpp'):
        lines = cpp.read_text(errors='replace').split('\n')
        for k, line in enumerate(lines[:-1]):
            m = re.match(r'\s*// 0x([0-9a-f]{8})\s*$', line)
            if not m:
                continue
            nxt = lines[k + 1].strip()
            if not nxt or nxt.startswith(('extern', '//', '#')):
                continue
            head = nxt.split('=')[0].split('[')[0]
            if '(' in head and not re.search(r'\(\s*\*', head):
                continue
            name = re.findall(r'[A-Za-z_]\w*', head.replace('(*', ' '))
            if name:
                out.append((int(m.group(1), 16), cpp.relative_to(ROOT / 'source').as_posix(), name[-1]))
    return out


def copies(dll):
    pe = pefile.PE(dll, fast_load=True)
    sec = [s for s in pe.sections if s.Name.startswith(b'.data')][0]
    data = sec.get_data()
    return sec.VirtualAddress, sec.VirtualAddress + len(data), [sec.VirtualAddress + m.start() for m in PATTERN.finditer(data)]


def our_addresses(map_path, names):
    found = {}
    for line in open(map_path, encoding='latin1'):
        m = re.match(r'\s*0003:[0-9a-f]{8}\s+(\S+)\s+([0-9a-f]{8})', line)
        if not m:
            continue
        sym = m.group(1)
        base = re.match(r'\?(\w+)@@', sym) or re.match(r'_(\w+)$', sym)
        if base and base.group(1) in names:
            found.setdefault(base.group(1), int(m.group(2), 16) - 0x10000000)
    return found


def sequence(lo, hi, cps, glob):
    items = [(c, 'C', '') for c in cps] + [(a, 'G', f) for a, f in glob if lo <= a < hi]
    items.sort()
    seq, run = [], 0
    for _, kind, f in items:
        if kind == 'C':
            run += 1
        else:
            if not seq or seq[-1][1] != f or run:
                seq.append([run, f])
            run = 0
    seq.append([run, 'END'])
    return seq


def main():
    dll = sys.argv[1] if len(sys.argv) > 1 else str(OURS / 'samp.dll')
    mp = sys.argv[2] if len(sys.argv) > 2 else str(OURS / 'samp.map')
    glob = known_globals()
    lo1, hi1, c1 = copies(REF)
    lo2, hi2, c2 = copies(dll)
    ours = our_addresses(mp, {n for _, _, n in glob})
    g1 = [(a, f) for a, f, n in glob]
    g2 = [(ours[n], f) for a, f, n in glob if n in ours]
    # keep only globals present in both, so gaps are comparable
    both = {n for _, _, n in glob if n in ours}
    g1 = [(a, f) for a, f, n in glob if n in both]
    s1 = sequence(lo1, hi1, c1, g1)
    s2 = sequence(lo2, hi2, c2, g2)
    print(f'copies: original {len(c1)}, ours {len(c2)}; globals compared {len(both)}')
    # collapse to per-file gap counts in order of first appearance
    def collapse(seq):
        out = []
        for run, f in seq:
            if out and out[-1][1] == f:
                out[-1][0] += run
            else:
                out.append([run, f])
        return out
    a, b = collapse(s1), collapse(s2)
    import difflib
    sm = difflib.SequenceMatcher(a=[f for _, f in a], b=[f for _, f in b], autojunk=False)
    for op, i1, i2, j1, j2 in sm.get_opcodes():
        if op == 'equal':
            for k in range(i2 - i1):
                x, y = a[i1 + k], b[j1 + k]
                mark = '' if x[0] == y[0] else '   <-- %+d' % (x[0] - y[0])
                print(f'{x[0]:3} {y[0]:3}  before {x[1]}{mark}')
        else:
            for x in a[i1:i2]:
                print(f'{x[0]:3}   -  before {x[1]}   (original order)')
            for y in b[j1:j2]:
                print(f'  - {y[0]:3}  before {y[1]}   (our order)')


main()
