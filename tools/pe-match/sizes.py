"""Size budget per component: original vs ours, for functions paired by unique name.

    python tools/pe-match/sizes.py [dll [map]]
"""
from pathlib import Path
import collections
import sys

sys.path.insert(0, str(Path(__file__).parent))
import funcdiff as fd  # noqa: E402
import link_order as lo  # noqa: E402

out_dir = lo.ROOT / 'build' / 'binaries' / 'Release DL ordered'
dll = Path(sys.argv[1]) if len(sys.argv) > 1 else out_dir / 'samp.dll'
mp = Path(sys.argv[2]) if len(sys.argv) > 2 else dll.with_suffix('.map')
funcs = fd.our_functions(mp)
idx = fd.name_index(funcs)
ref, ours = fd.Image(fd.REFERENCE), fd.Image(dll)
orig_total, paired_o, paired_u, unpaired = (collections.Counter() for _ in range(4))
used = set()
for rva, size, r in fd.catalog_rows():
    comp = r['component'] or '?'
    if size <= 0 or rva >= 0x116000:
        continue
    orig_total[comp] += size
    cand = idx.get(''.join(lo.qualified(r['method'])))
    if cand and len(cand) == 1:
        sym = cand[0]
        used.add(sym)
        paired_o[comp] += len(ref.body(rva, size))
        paired_u[comp] += len(ours.body(*funcs[sym][:2]))
    else:
        unpaired[comp] += size
ours_unpaired = collections.Counter()
for sym, (rva, size, tok) in funcs.items():
    if sym not in used:
        ours_unpaired[tok.split(':')[0] if ':' in tok else 'saco'] += size
print(f"{'component':34} {'orig':>8} {'paired o':>9} {'paired u':>9} {'delta':>7} {'orig unpaired':>13}")
for c in sorted(orig_total, key=lambda c: -orig_total[c]):
    print(f'{c:34} {orig_total[c]:8} {paired_o[c]:9} {paired_u[c]:9} {paired_u[c] - paired_o[c]:+7} {unpaired[c]:13}')
print('our functions without a catalog pair, by library:', dict(ours_unpaired))

if '--top' in sys.argv:
    rows = []
    for rva, size, r in fd.catalog_rows():
        if size <= 0 or rva >= 0x116000:
            continue
        cand = idx.get(''.join(lo.qualified(r['method'])))
        if cand and len(cand) == 1:
            o, u = len(ref.body(rva, size)), len(ours.body(*funcs[cand[0]][:2]))
            rows.append((u - o, rva, o, u, r['component'], r['method'][:90]))
    rows.sort(reverse=True)
    for d, rva, o, u, c, m in rows[:40]:
        print(f'{d:+6} {rva:#08x} {o:6} {u:6} {c:12} {m}')
