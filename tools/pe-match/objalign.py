"""Place an object's unmatched functions in the original by section order and diff them.

    python tools/pe-match/objalign.py OBJ [--only SUBSTR] [--asm] [--ctx N]

Functions found byte-identical (objfind) anchor the object's layout; an
unmatched function is assumed to start at the previous one's end, aligned
to 16, as the linker lays COMDATs out in section order.
"""
from pathlib import Path
import argparse
import struct
import sys

import capstone

sys.path.insert(0, str(Path(__file__).parent))
import funcdiff as fd  # noqa: E402
import link_order as lo  # noqa: E402
import objfind as ofind  # noqa: E402
import objmatch as om  # noqa: E402


def sections(path):
    obj = Path(path).read_bytes()
    _, nsec, _, symoff, nsym, opt, _ = struct.unpack_from('<HHIIIHH', obj, 0)
    strtab = symoff + 18 * nsym
    names = {}
    i = 0
    while i < nsym:
        raw = obj[symoff + 18 * i:symoff + 18 * i + 8]
        val, sec, typ, cls, aux = struct.unpack_from('<IhHBB', obj, symoff + 18 * i + 8)
        if raw[:4] == b'\0\0\0\0':
            o = struct.unpack_from('<I', raw, 4)[0]
            name = obj[strtab + o:obj.index(b'\0', strtab + o)].decode('latin1')
        else:
            name = raw.rstrip(b'\0').decode('latin1')
        if cls == 2 and sec > 0 and typ == 0x20 and val == 0:
            names.setdefault(sec, name)
        i += 1 + aux
    return [names[k] for k in sorted(names)]


def bare(name):
    """Class::Method without return type, calling convention and parameters."""
    name = name.split('(')[0].strip()
    return name.split(' ')[-1]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('obj')
    ap.add_argument('--only')
    ap.add_argument('--asm', action='store_true')
    ap.add_argument('--ctx', type=int, default=3)
    ap.add_argument('--at', type=lambda x: int(x, 0), help='original address of --only, when the layout guess is wrong')
    a = ap.parse_args()
    img = fd.Image(fd.REFERENCE)
    va, text = ofind.text_section(img)
    funcs = om.coff_functions(a.obj)
    und = lo.undecorate(funcs)
    order = [s for s in sections(a.obj) if s in funcs]
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    import collections
    cat = collections.defaultdict(list)
    short = collections.defaultdict(list)
    for rva, size, r in fd.catalog_rows():
        if size > 0:
            cat[''.join(lo.qualified(r['method']))].append(rva)
            short[bare(r['method'])].append(rva)
    prev_end = None
    for sym in order:
        body, fields = funcs[sym]
        pat, n = ofind.pattern(body, fields)
        m = pat.search(text) if n >= 8 else None
        name = und.get(sym, sym)
        if m:
            prev_end = va + m.start() + n
            continue
        hits = cat.get(''.join(lo.qualified(name)), []) or short.get(bare(name), [])
        if a.at and a.only and a.only in name:
            at = a.at
        elif len(hits) == 1:
            at = hits[0]
        elif prev_end is None:
            print(f'??????? {n:5} {name[:110]}')
            continue
        else:
            at = (prev_end + 15) & ~15
        orig = om.original(img, at, n + 64, fields)
        same = sum(1 for i in range(n) if i < len(orig) and orig[i] == body[i])
        print(f'{at:#08x} {n:5} {100 * same // max(n, 1):3}% {name[:110]}')
        if a.asm and (not a.only or a.only in name):
            mine = bytearray(body[:n])
            for f in fields:
                mine[f:f + 4] = b'\0\0\0\0'
            raw = img.data[img.off(at):img.off(at) + n + 48]
            o = [f'{i.mnemonic} {i.op_str}' for i in md.disasm(bytes(raw), 0)]
            b = [f'{i.mnemonic} {i.op_str}' for i in md.disasm(bytes(mine), 0)]
            import difflib
            for line in difflib.unified_diff(o, b, 'orig', 'ours', n=a.ctx, lineterm=''):
                print('   ', line)
        prev_end = at + n
    return 0


if __name__ == '__main__':
    main()
