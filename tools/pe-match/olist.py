"""Annotated disassembly of the original: call targets and string literals named.

    python tools/pe-match/olist.py RVA|NAME-SUBSTR [SIZE]

With a name, the catalog entries containing it are listed, or the only one listed.
"""
from pathlib import Path
import re
import sys

import capstone

sys.path.insert(0, str(Path(__file__).parent))
import funcdiff as fd  # noqa: E402

BASE = 0x10000000


def main():
    img = fd.Image(fd.REFERENCE)
    rows = {rva: (size, r['method']) for rva, size, r in fd.catalog_rows()}
    arg = sys.argv[1]
    if re.fullmatch(r'0x[0-9a-fA-F]+', arg):
        rva = int(arg, 16)
        size = int(sys.argv[2], 0) if len(sys.argv) > 2 else rows[rva][0]
    else:
        hits = [(r, s, m) for r, (s, m) in rows.items() if arg in m]
        if len(hits) != 1:
            for r, s, m in sorted(hits):
                print(f'{r:#08x} {s:6} {m[:120]}')
            return
        rva, size, m = hits[0]
        print(f'; {m} at {rva:#x}, {size} bytes')
    code = img.data[img.off(rva):img.off(rva) + size]
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)

    def note(v):
        if v in rows:
            return rows[v][1][:80]
        r = v - BASE
        if 0 < r < 0x200000:
            try:
                o = img.off(r)
            except Exception:
                return None
            s = img.data[o:o + 80].split(b'\0')[0]
            if len(s) >= 3 and all(32 <= c < 127 for c in s):
                return repr(s.decode())
            if r in rows:
                return rows[r][1][:80]
        return None

    for i in md.disasm(code, rva):
        s = f'{i.address:06x}  {i.mnemonic} {i.op_str}'
        notes = []
        if i.mnemonic in ('call', 'jmp') and i.op_str.startswith('0x'):
            t = int(i.op_str, 16)
            if t in rows:
                notes.append(rows[t][1][:80])
        for h in re.findall(r'0x[0-9a-f]{7,8}', i.op_str):
            n = note(int(h, 16))
            if n:
                notes.append(n)
        print(s + ('   ; ' + ' | '.join(notes) if notes else ''))


if __name__ == '__main__':
    main()
