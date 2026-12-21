"""Reorder the .text COMDATs of an object: objorder.py file.obj order.txt

The order file lists function symbols, one per line. "@after X Y" moves the section that holds X
behind the one that holds Y (and behind the eh tables of Y). "@drop X" keeps the section of X out of
the link (IMAGE_SCN_LNK_REMOVE). The linker lays sections out by section
number, so only section headers move; code and relocations stay as the compiler wrote them."""
from pathlib import Path
import struct
import sys


class Obj:
    def __init__(self, path):
        self.d = bytearray(Path(path).read_bytes())
        d = self.d
        self.nsec, _, self.symptr, self.nsym, opt = struct.unpack_from('<HIIIH', d, 2)
        self.sectab = 20 + opt
        self.strtab = self.symptr + 18 * self.nsym
        self.secs = [bytes(d[self.sectab + 40 * i:self.sectab + 40 * i + 40]) for i in range(self.nsec)]
        self.syms = {}  # index -> (name, value, section, class, naux)
        i = 0
        while i < self.nsym:
            o = self.symptr + 18 * i
            raw = bytes(d[o:o + 8])
            if raw[:4] == b'\0\0\0\0':
                s = self.strtab + struct.unpack_from('<I', raw, 4)[0]
                name = bytes(d[s:d.index(0, s)]).decode('latin1')
            else:
                name = raw.rstrip(b'\0').decode('latin1')
            val, sec, _, cls, aux = struct.unpack_from('<IhHBB', d, o + 8)
            self.syms[i] = (name, val, sec, cls, aux)
            i += 1 + aux
        # the function that owns each .text section
        self.owner = {}
        for name, val, sec, cls, aux in self.syms.values():
            if sec > 0 and val == 0 and self.is_text(sec) and name != '.text' and sec not in self.owner:
                self.owner[sec] = name

    def is_text(self, n):
        return self.secs[n - 1][:8].rstrip(b'\0') == b'.text'


def reorder(path, lines):
    o = Obj(path)
    names = [l for l in lines if l[0] != '@']
    rank = {n: i for i, n in enumerate(names)}
    slots = [n for n in range(1, o.nsec + 1) if o.is_text(n) and o.owner.get(n) in rank]
    missing = set(rank) - {o.owner[n] for n in slots}
    if missing:
        sys.exit('objorder: %s lacks %s' % (path, sorted(missing)))
    want = dict(zip(slots, sorted(slots, key=lambda n: rank[o.owner[n]])))
    # associative sections (eh tables, debug info) have to follow the function they belong to
    follow = {}
    for i, (name, val, sec, cls, aux) in o.syms.items():
        p = o.symptr + 18 * i + 18
        if cls == 3 and aux and val == 0 and sec > 0 and o.d[p + 14] == 5:
            follow[sec] = (struct.unpack_from('<H', o.d, p + 12)[0], p + 12)
    # they stay in place while that holds and move right behind the function otherwise
    order, done, late = [], set(), {}
    for n in range(1, o.nsec + 1):
        if n in follow and follow[n][0] in want and follow[n][0] not in done:
            late.setdefault(follow[n][0], []).append(n)
            continue
        n = want.get(n, n)
        order += [n] + late.pop(n, [])
        done.add(n)
    where = {}
    for name, val, sec, cls, aux in o.syms.values():
        if sec > 0:
            where.setdefault(name, sec)
    for line in lines:
        if line.startswith('@drop '):
            x = where[line.split()[1]]
            o.secs[x - 1] = o.secs[x - 1][:36] + struct.pack('<I', struct.unpack_from('<I', o.secs[x - 1], 36)[0] | 0x800)
        elif line.startswith('@after '):
            _, x, y = line.split()
            x, y = where[x], where[y]
            block = [x] + sorted(k for k, (parent, _) in follow.items() if parent == x)
            order = [k for k in order if k not in block]
            tail = max(order.index(k) for k in [y] + [k for k, (parent, _) in follow.items() if parent == y and k in order])
            order[tail + 1:tail + 1] = block
    assert sorted(order) == list(range(1, o.nsec + 1))
    new = {old: i + 1 for i, old in enumerate(order)}
    for old, n in new.items():
        p = o.sectab + 40 * (n - 1)
        o.d[p:p + 40] = o.secs[old - 1]
    for i, (name, val, sec, cls, aux) in o.syms.items():
        if sec > 0:
            struct.pack_into('<h', o.d, o.symptr + 18 * i + 12, new[sec])
    for parent, p in follow.values():
        struct.pack_into('<H', o.d, p, new[parent])
    Path(path).write_bytes(o.d)


if __name__ == '__main__':
    reorder(sys.argv[1], Path(sys.argv[2]).read_text().split('\n')[:-1])
