"""Per-function comparison of linked samp.dll builds.

    funcdiff.py match  <dll> [--map M]        functions equal to the reference (address fields masked)
    funcdiff.py diff   <old.dll> <new.dll>    functions whose code changed between two of our builds
    funcdiff.py stray  [--map M]              catalog functions placed away from their object in the original

A function's extent is taken from the map (ours) or the catalog (original):
up to the next symbol, without trailing CC/90 padding. Masked: HIGHLOW
relocation fields, and rel32 of E8/E9 whose target lies outside the function.
"""
from pathlib import Path
import argparse
import collections
import csv
import struct
import sys

sys.path.insert(0, str(Path(__file__).parent))
import link_order as lo  # noqa: E402

WORK = lo.ROOT.parents[1]
CATALOG = WORK / 'methods' / 'all.tsv'
# PEMATCH_REF=samp-server.exe compares against another original (e.g. the server)
REFERENCE = WORK / 'references' / __import__('os').environ.get('PEMATCH_REF', 'samp.dll')


class Image:
    def __init__(self, path):
        self.data = Path(path).read_bytes()
        d = self.data
        e = struct.unpack_from('<I', d, 0x3c)[0]
        n = struct.unpack_from('<H', d, e + 6)[0]
        oh = struct.unpack_from('<H', d, e + 20)[0]
        self.secs = []
        for k in range(n):
            _, vs, va, rs, ra = struct.unpack_from('<8sIIII', d, e + 24 + oh + 40 * k)
            self.secs.append((va, max(vs, rs), ra))
        rva, size = struct.unpack_from('<II', d, e + 24 + 96 + 5 * 8)
        self.relocs = set()
        if not rva:  # an .exe without base relocations
            return
        off, end = self.off(rva), self.off(rva) + size
        while off < end:
            page, block = struct.unpack_from('<II', d, off)
            if not block:
                break
            for k in range(8, block, 2):
                ent = struct.unpack_from('<H', d, off + k)[0]
                if ent >> 12 == 3:
                    self.relocs.add(page + (ent & 0xfff))
            off += block

    def off(self, rva):
        for va, size, ra in self.secs:
            if va <= rva < va + size:
                return ra + rva - va
        raise ValueError(hex(rva))

    def body(self, rva, size):
        raw = bytearray(self.data[self.off(rva):self.off(rva) + size])
        while raw and raw[-1] in (0xcc, 0x90):
            raw.pop()
        n = len(raw)
        mask = set()
        for r in self.relocs:
            if rva <= r < rva + n:
                mask.update(range(r - rva, min(r - rva + 4, n)))
        for i in range(n - 4):
            if raw[i] in (0xe8, 0xe9) and i not in mask:
                tgt = rva + i + 5 + struct.unpack_from('<i', raw, i + 1)[0]
                if not rva <= tgt < rva + n:
                    mask.update(range(i + 1, i + 5))
        for i in mask:
            raw[i] = 0
        return bytes(raw)


def our_functions(mappath):
    rows = lo.read_map(mappath)
    out = {}
    for i, (rva, sym, tok) in enumerate(rows):
        nxt = rows[i + 1][0] if i + 1 < len(rows) else rva
        if nxt > rva >= 0x1000 and sym not in out:
            out[sym] = (rva, nxt - rva, tok)
    return out


def catalog_rows():
    rows = sorted(csv.DictReader(open(CATALOG, encoding='utf-8-sig'), delimiter='\t'),
                  key=lambda r: int(r['rva'], 16))
    for i, r in enumerate(rows):
        rva = int(r['rva'], 16)
        nxt = int(rows[i + 1]['rva'], 16) if i + 1 < len(rows) else rva
        yield rva, nxt - rva, r


def name_index(funcs):
    names = lo.undecorate(funcs)
    idx = collections.defaultdict(list)
    for sym in funcs:
        n, p = lo.qualified(names.get(sym, sym))
        idx[n + p].append(sym)
    return idx


def cmd_match(args):
    dll = Path(args.dll)
    funcs = our_functions(args.map or dll.with_suffix('.map'))
    ref, ours = Image(REFERENCE), Image(dll)
    idx = name_index(funcs)
    total = same = 0
    per = collections.Counter()
    listing = []
    for rva, size, r in catalog_rows():
        cand = idx.get(''.join(lo.qualified(r['method'])))
        if not cand or len(cand) != 1 or size <= 0:
            continue
        sym = cand[0]
        orva, osize, tok = funcs[sym]
        total += 1
        ok = ref.body(rva, size) == ours.body(orva, osize)
        same += ok
        per[(r['component'], ok)] += 1
        listing.append(f"{rva:#08x}\t{'=' if ok else 'x'}\t{r['method']}")
    if args.list:
        Path(args.list).write_text('\n'.join(listing) + '\n', encoding='utf-8')
    print(f'equal bodies (address fields masked): {same}/{total} uniquely named')
    for comp in sorted({c for c, _ in per}):
        print(f'  {comp:30s} {per[(comp, True)]:5d}/{per[(comp, True)] + per[(comp, False)]}')


def cmd_diff(args):
    old, new = Path(args.old), Path(args.new)
    fo, fn = our_functions(old.with_suffix('.map')), our_functions(new.with_suffix('.map'))
    io, inew = Image(old), Image(new)
    changed = [s for s in fo if s in fn and io.body(*fo[s][:2]) != inew.body(*fn[s][:2])]
    gone = [s for s in fo if s not in fn]
    added = [s for s in fn if s not in fo]
    print(f'changed {len(changed)}, removed {len(gone)}, added {len(added)}')
    names = lo.undecorate(changed + gone + added)
    for tag, lst in (('~', changed), ('-', gone), ('+', added)):
        for s in lst:
            print(f'  {tag} {names.get(s, s)}  [{(fo.get(s) or fn.get(s))[2]}]')


def cmd_stray(args):
    mappath = args.map or lo.ROOT / 'build' / 'binaries' / 'Release DL' / 'samp.map'
    ours = lo.read_map(mappath)
    anchors, _ = lo.derive_order(CATALOG, ours)
    funcs = our_functions(mappath)
    idx = name_index(funcs)
    rows = list(catalog_rows())
    # Owner object per original function (unique name only); region = object whose anchor precedes.
    starts = sorted((rva, o) for o, rva in anchors.items())
    import bisect
    def region(rva):
        k = bisect.bisect_right([s for s, _ in starts], rva) - 1
        return starts[k][1] if k >= 0 else None
    shown = 0
    for rva, size, r in rows:
        if r['group'] != 'SA-MP':
            continue
        cand = idx.get(''.join(lo.qualified(r['method'])))
        if not cand or len(cand) != 1:
            continue
        own = lo.obj_id(funcs[cand[0]][2])
        if own not in anchors:
            continue
        here = region(rva)
        # stray: lies before its own object's anchor, inside another object's span
        if rva < anchors[own] and here != own:
            nxt = next((o for s, o in starts if s > rva), None)
            print(f'{rva:#08x} {size:5d}  {r["method"][:70]:70s} own={own[1]:22s} before={nxt[1] if nxt else "-"}')
            shown += 1
            if args.limit and shown >= args.limit:
                break


def main():
    ap = argparse.ArgumentParser()
    sub = ap.add_subparsers(dest='cmd', required=True)
    m = sub.add_parser('match'); m.add_argument('dll'); m.add_argument('--map'); m.add_argument('--list')
    d = sub.add_parser('diff'); d.add_argument('old'); d.add_argument('new')
    s = sub.add_parser('stray'); s.add_argument('--map'); s.add_argument('--limit', type=int, default=0)
    args = ap.parse_args()
    {'match': cmd_match, 'diff': cmd_diff, 'stray': cmd_stray}[args.cmd](args)


if __name__ == '__main__':
    main()
