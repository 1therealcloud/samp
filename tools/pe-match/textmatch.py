"""How much of the original .text a linked samp.dll reproduces, without the catalog.

    python tools/pe-match/textmatch.py [DLL] [--map M] [--list FILE] [-v]

Our .text is cut at every symbol of the map (publics and statics, so static
functions, asm and EH funclets are included). Each piece, without trailing
CC/90 padding, is looked up in the original .text with its address fields as
wildcards: HIGHLOW relocation fields, and rel32 of call/jmp/jcc whose target
lies outside the piece. A piece is first tried where its matched neighbour puts it
(same distance as in our build); otherwise, if it has at least --min bytes,
anywhere. Each original byte is claimed once, larger pieces first.

The result is the share of the original .text covered by claimed pieces;
padding between them (CC/90/00) is left out of the total.
"""
from pathlib import Path
import argparse
import collections
import re
import struct
import sys

sys.path.insert(0, str(Path(__file__).parent))
import capstone  # noqa: E402
import funcdiff as fd  # noqa: E402
import link_order as lo  # noqa: E402

DEFAULT = lo.ROOT / 'build' / 'ninja' / 'bin' / 'samp.dll'
PAD = (0xcc, 0x90, 0x00)
MD = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)


def text_range(img):
    d = img.data
    e = struct.unpack_from('<I', d, 0x3c)[0]
    oh = struct.unpack_from('<H', d, e + 20)[0]
    _, vs, va, rs, _ = struct.unpack_from('<8sIIII', d, e + 24 + oh)
    return va, va + min(vs, rs)


def pieces(img, mappath):
    start, end = text_range(img)
    rows = [r for r in lo.read_map(mappath) if start <= r[0] < end]
    addrs = sorted({r[0] for r in rows} | {end})
    owner = {}
    for rva, sym, tok in rows:
        owner.setdefault(rva, (sym, tok))
    out = []
    for a, b in zip(addrs, addrs[1:]):
        raw = img.data[img.off(a):img.off(a) + b - a]
        n = len(raw)
        while n and raw[n - 1] in (0xcc, 0x90):
            n -= 1
        if not n:
            continue
        wild = set()
        for r in img.relocs:
            if a <= r < a + n:
                wild.update(range(r - a, min(r - a + 4, n)))
        # rel32 of call/jmp/jcc leaving the piece; decoding stops at data
        pos = 0
        for ins in MD.disasm(bytes(raw[:n]), a):
            pos = ins.address - a + ins.size
            if ins.size >= 5 and ins.bytes[0] in (0xe8, 0xe9) or ins.size == 6 and ins.bytes[0] == 0x0f and 0x80 <= ins.bytes[1] <= 0x8f:
                tgt = ins.address + ins.size + struct.unpack_from('<i', ins.bytes, ins.size - 4)[0]
                if not a <= tgt < a + n:
                    wild.update(range(pos - 4, pos))
        for i in range(pos, n - 4):
            if raw[i] in (0xe8, 0xe9) and i not in wild:
                tgt = a + i + 5 + struct.unpack_from('<i', raw, i + 1)[0]
                if not a <= tgt < a + n:
                    wild.update(range(i + 1, i + 5))
        sym, tok = owner[a]
        out.append((a, raw[:n], wild, sym, tok))
    return out


def regex(body, wild):
    return re.compile(b''.join(b'.' if i in wild else re.escape(body[i:i + 1]) for i in range(len(body))), re.S)


def group(tok):
    return tok.split(':')[0] if ':' in tok else 'saco'


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('dll', nargs='?', default=str(DEFAULT))
    ap.add_argument('--map')
    ap.add_argument('--min', type=int, default=16)
    ap.add_argument('--list')
    ap.add_argument('-v', action='store_true')
    a = ap.parse_args()
    dll = Path(a.dll)
    ref, ours = fd.Image(fd.REFERENCE), fd.Image(dll)
    rs, re_ = text_range(ref)
    text = ref.data[ref.off(rs):ref.off(rs) + re_ - rs]
    ps = pieces(ours, a.map or dll.with_suffix('.map'))

    claimed = bytearray(len(text))
    where = {}

    def fits(k, pos):
        a_, body, wild, _, _ = ps[k]
        if pos < 0 or pos + len(body) > len(text) or any(claimed[pos:pos + len(body)]):
            return False
        return all(i in wild or text[pos + i] == body[i] for i in range(len(body)))

    def claim(k, pos):
        where[k] = pos
        claimed[pos:pos + len(ps[k][1])] = b'\1' * len(ps[k][1])

    # free search, largest first
    for k in sorted(range(len(ps)), key=lambda k: -len(ps[k][1])):
        body, wild = ps[k][1], ps[k][2]
        if len(body) < a.min:
            continue
        # several candidates (wildcards): our own address wins, else the first
        hits = [m.start() for m in regex(body, wild).finditer(text) if not any(claimed[m.start():m.end()])]
        if hits:
            claim(k, ps[k][0] - rs if ps[k][0] - rs in hits else hits[0])
    # then neighbours: pieces next to a placed one, at the same distance
    def neighbours():
        changed = True
        while changed:
            changed = False
            for k in range(len(ps)):
                if k in where:
                    continue
                for j in (k - 1, k + 1):
                    if j in where and 0 <= j < len(ps):
                        pos = where[j] + ps[k][0] - ps[j][0]
                        if fits(k, pos):
                            claim(k, pos)
                            changed = True
                            break

    neighbours()
    def place_run(run):
        a0 = ps[run[0]][0]
        n = ps[run[-1]][0] + len(ps[run[-1]][1]) - a0
        # enough fixed (non-address) bytes in the pieces themselves
        if len(run) < 2 or sum(len(ps[j][1]) - len(ps[j][2]) for j in run) < a.min:
            return
        body = bytes(ours.data[ours.off(a0):ours.off(a0) + n])
        wild = {ps[j][0] - a0 + i for j in run for i in ps[j][2]}
        for m in regex(body, wild).finditer(text):
            if not any(claimed[m.start():m.end()]):
                for j in run:
                    claim(j, m.start() + ps[j][0] - a0)
                return
        # one differing piece must not drop the whole run: retry the halves
        half = len(run) // 2
        if half >= 2:
            place_run(run[:half])
            place_run(run[half:])

    # runs of small unplaced pieces of one object (EH funclets and the like),
    # searched together with the padding between them, which must match too
    k = 0
    while k < len(ps):
        if k in where or len(ps[k][1]) >= a.min:
            k += 1
            continue
        run = [k]
        while run[-1] + 1 < len(ps) and run[-1] + 1 not in where and len(ps[run[-1] + 1][1]) < a.min \
                and ps[run[-1] + 1][4] == ps[k][4]:
            run.append(run[-1] + 1)
        k = run[-1] + 1
        place_run(run)
    neighbours()

    # original bytes: covered, and padding left out of the total
    pad = 0
    i = 0
    while i < len(text):
        if claimed[i]:
            i += 1
            continue
        j = i
        while j < len(text) and not claimed[j]:
            j += 1
        gap = text[i:j]
        lead = len(gap) - len(gap.lstrip(bytes(PAD)))
        pad += len(gap) if lead == len(gap) else lead
        i = j
    cov = sum(claimed)
    total = len(text) - pad

    per = collections.defaultdict(lambda: [0, 0])
    listing = []
    for k, (rva, body, _, sym, tok) in enumerate(ps):
        g = per[group(tok)]
        g[1] += len(body)
        if k in where:
            g[0] += len(body)
        listing.append(f"{rva:#08x}\t{(rs + where[k]) if k in where else 0:#08x}\t{len(body)}\t{tok}\t{sym}")
    if a.list:
        Path(a.list).write_text('\n'.join(listing) + '\n', encoding='utf-8')

    print(f'original .text covered: {cov}/{total} bytes ({100 * cov / total:.1f}%)')
    ob = sum(len(p[1]) for p in ps)
    print(f'our .text reproduced:   {sum(v[0] for v in per.values())}/{ob} bytes in {len(where)}/{len(ps)} pieces')
    for g, (m, t) in sorted(per.items(), key=lambda x: -x[1][1]):
        print(f'  {g:16s} {m:8d}/{t:<8d} {100 * m / t:5.1f}%')

    # placement: what a byte-identical image needs, beyond the code existing somewhere
    home = [k for k in where if rs + where[k] == ps[k][0]]
    hb = sum(len(ps[k][1]) for k in home)
    print(f'at the original address: {hb}/{total} bytes ({100 * hb / total:.1f}%) in {len(home)} pieces')
    # within each object: pieces at the offset most of that object has (shifts from earlier objects ignored)
    deltas = collections.defaultdict(collections.Counter)
    for k in where:
        deltas[ps[k][4]][rs + where[k] - ps[k][0]] += len(ps[k][1])
    lay = sum(len(ps[k][1]) for k in where if rs + where[k] - ps[k][0] == deltas[ps[k][4]].most_common(1)[0][0])
    whole = [t for t, d in deltas.items() if len(d) == 1 and all(k in where for k in range(len(ps)) if ps[k][4] == t)]
    print(f'laid out like the original within their object: {lay}/{total} bytes ({100 * lay / total:.1f}%); '
          f'{len(whole)}/{len(deltas)} objects entirely')
    # raw bytes: the share of .text already identical, relocated addresses included
    os_, oe = text_range(ours)
    mine = ours.data[ours.off(os_):ours.off(os_) + oe - os_]
    same = sum(1 for x, y in zip(mine, text) if x == y) if os_ == rs else 0
    print(f'identical raw .text bytes: {same}/{len(text)} ({100 * same / len(text):.1f}%)')
    for k in range(len(ps)):
        if k not in home:
            o = f'{rs + where[k]:#08x}' if k in where else 'none'
            print(f'first piece off its address: {ps[k][0]:#08x} (original {o}) {ps[k][4]} {ps[k][3][:70]}')
            break
    for k in range(len(ps)):
        if k not in home and k in where:
            print(f'first matched piece off its address: {ps[k][0]:#08x} (original {rs + where[k]:#08x}) '
                  f'{ps[k][4]} {ps[k][3][:70]}')
            break
    if a.v:
        miss = sorted(((len(p[1]), p[4], p[3]) for k, p in enumerate(ps) if k not in where), reverse=True)
        for n, tok, sym in miss[:40]:
            print(f'    {n:6d} {tok:28s} {sym[:90]}')


if __name__ == '__main__':
    main()
