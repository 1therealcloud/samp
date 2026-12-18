"""Compare functions in COFF .obj files against the original, without linking.

    python tools/pe-match/objmatch.py OBJ... [--list FILE] [-v]

Each COMDAT function (one per section with /Gy) is paired with the catalog by
its undecorated name. Bytes covered by relocations are zeroed in the object;
in the original, HIGHLOW fields and E8/E9 rel32 leaving the function are zeroed
(funcdiff.Image.body). Trailing CC/90 padding is ignored on both sides.
"""
from pathlib import Path
import argparse
import collections
import struct
import sys

sys.path.insert(0, str(Path(__file__).parent))
import funcdiff as fd  # noqa: E402
import link_order as lo  # noqa: E402


def coff_functions(path):
    obj = Path(path).read_bytes()
    _, nsec, _, symoff, nsym, opt, _ = struct.unpack_from('<HHIIIHH', obj, 0)
    secs = []
    for i in range(nsec):
        name, vs, va, size, raw, rel, ln, nrel, nln, ch = struct.unpack_from('<8sIIIIIIHHI', obj, 20 + opt + 40 * i)
        data = bytearray(obj[raw:raw + size]) if raw else bytearray(size)
        fields = []
        for k in range(nrel):
            off, _, typ = struct.unpack_from('<IIH', obj, rel + 10 * k)
            if typ in (6, 0x14, 7):  # DIR32, REL32, DIR32NB
                data[off:off + 4] = b'\0\0\0\0'
                fields.append(off)
        secs.append((name.rstrip(b'\0'), (bytes(data), fields), ch))
    strtab = symoff + 18 * nsym
    out = {}
    used = set()
    i = 0
    while i < nsym:
        raw = obj[symoff + 18 * i:symoff + 18 * i + 8]
        val, sec, typ, cls, aux = struct.unpack_from('<IhHBB', obj, symoff + 18 * i + 8)
        if raw[:4] == b'\0\0\0\0':
            o = struct.unpack_from('<I', raw, 4)[0]
            name = obj[strtab + o:obj.index(b'\0', strtab + o)].decode('latin1')
        else:
            name = raw.rstrip(b'\0').decode('latin1')
        if cls in (2, 3) and sec > 0 and typ == 0x20 and val == 0:
            sname, data, ch = secs[sec - 1]
            if sname == b'.text' and sec not in used:
                out[name] = data
                used.add(sec)
        i += 1 + aux
    # .text without a function symbol at offset 0 (asm objects): keep it under the section name
    for k, (sname, data, ch) in enumerate(secs, 1):
        if sname == b'.text' and k not in used and data[0]:
            out[f'{Path(path).name}:.text#{k}'] = data
    return out


def original(ref, rva, size, fields):
    """Original bytes with HIGHLOW fixups and the object's own relocation fields zeroed."""
    raw = bytearray(ref.data[ref.off(rva):ref.off(rva) + size])
    for r in ref.relocs:
        if rva <= r < rva + size:
            raw[r - rva:r - rva + 4] = b'\0\0\0\0'
    for f in fields:
        raw[f:f + 4] = b'\0\0\0\0'
    return strip(raw[:size])


def strip(b):
    b = bytearray(b)
    while b and b[-1] in (0xcc, 0x90):
        b.pop()
    return bytes(b)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('objs', nargs='+')
    ap.add_argument('--list')
    ap.add_argument('-v', action='store_true')
    ap.add_argument('--show', type=lambda x: int(x, 0), help='print differing bytes of the function at this RVA')
    a = ap.parse_args()
    cat = collections.defaultdict(list)
    for rva, size, r in fd.catalog_rows():
        if size > 0:
            cat[''.join(lo.qualified(r['method']))].append((rva, size))
    ref = fd.Image(fd.REFERENCE)
    funcs = {}
    for o in a.objs:
        for sym, body in coff_functions(o).items():
            funcs.setdefault(sym, (Path(o).name, body))
    und = lo.undecorate(funcs)
    per = collections.defaultdict(lambda: [0, 0])
    lines = []
    for sym, (obj, body) in sorted(funcs.items()):
        key = ''.join(lo.qualified(und.get(sym, sym)))
        hits = cat.get(key)
        if not hits or len(hits) != 1:
            continue
        rva, size = hits[0]
        body, fields = body
        orig = original(ref, rva, size, fields)
        ok = orig == strip(body)
        if a.show == rva:
            mine = strip(body)
            diff = [i for i in range(max(len(orig), len(mine))) if orig[i:i + 1] != mine[i:i + 1]]
            print(f'{und.get(sym, sym)}: {len(diff)} bytes differ')
            for i in diff[:40]:
                print(f'  +{i:#06x} orig {orig[i:i + 1].hex() or "--"} ours {mine[i:i + 1].hex() or "--"}')
        per[obj][0] += ok
        per[obj][1] += 1
        lines.append(f"{rva:#08x}\t{'=' if ok else 'x'}\t{len(orig)}\t{len(strip(body))}\t{obj}\t{und.get(sym, sym)[:120]}")
    tot = [sum(v[0] for v in per.values()), sum(v[1] for v in per.values())]
    if a.v:
        for obj in sorted(per):
            print(f'{obj:34} {per[obj][0]:4}/{per[obj][1]}')
    print(f'equal: {tot[0]}/{tot[1]}')
    if a.list:
        Path(a.list).write_text('\n'.join(sorted(lines)) + '\n', encoding='utf-8')


if __name__ == '__main__':
    main()
