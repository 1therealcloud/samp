"""Relink samp.dll with objects ordered as in the original binary.

Uses the objects of a normal devenv build. Derives the original object order
from the address catalog (work/methods/all.tsv), links the saco objects plus
the RakNet and LZMA objects in that order, then compares with the reference.

    python tools/pe-match/link_order.py --config "Release DL"
"""
from pathlib import Path
import argparse
import collections
import csv
import html
import json
import re
import struct
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[2]
VC = Path(r'C:\Program Files (x86)\Microsoft Visual Studio .NET 2003')
DIRECT = {'RakNet': 'RakNet', 'lzma': 'lzma'}  # map lib name -> intermediate project dir
SYM = re.compile(r'\s*0001:([0-9a-f]{8})\s+(\S+)\s+([0-9a-f]{8})\s+(?:f\s+)?(?:i\s+)?(\S+)\s*$')


def vs_env():
    bat = VC / 'Common7' / 'Tools' / 'vsvars32.bat'
    script = Path(__file__).with_name('_vsvars_env.cmd')
    script.write_text(f'@call "{bat}" >nul\n@set\n')
    try:
        out = subprocess.run(['cmd', '/d', '/c', str(script)], capture_output=True, text=True, errors='replace').stdout
    finally:
        script.unlink()
    return dict(line.split('=', 1) for line in out.splitlines() if '=' in line and not line.startswith('='))


def read_map(path):
    rows = []
    for line in Path(path).read_text(encoding='latin-1').splitlines():
        m = SYM.match(line)
        if m:
            rows.append((int(m.group(3), 16) - 0x10000000, m.group(2), m.group(4)))
    return sorted(set(rows))


def undecorate(names):
    exe = VC / 'Vc7' / 'bin' / 'undname.exe'
    out, names = {}, sorted(set(n for n in names if n.startswith('?')))
    for i in range(0, len(names), 80):
        chunk = names[i:i + 80]
        text = subprocess.run([str(exe), *chunk], capture_output=True, text=True, errors='replace').stdout
        pairs = re.findall(r'Undecoration of :- "(.*)"\s*\nis :- "(.*)"', text)
        out.update(pairs)
    return out


def qualified(sig):
    """'public: void __thiscall A::B<int>(int)' -> ('A::B<int>', '(int)')."""
    sig = sig.strip()
    depth, cut = 0, -1
    for i, ch in enumerate(sig):
        if ch == '<':
            depth += 1
        elif ch == '>':
            depth -= 1
        elif ch == '(' and depth == 0:
            cut = i
            break
    head, params = (sig, '') if cut < 0 else (sig[:cut], sig[cut:])
    depth, start = 0, 0
    for i, ch in enumerate(head):
        if ch == '<':
            depth += 1
        elif ch == '>':
            depth -= 1
        elif ch in ' *&' and depth == 0 and not head[i + 1:].startswith('operator') and 'operator' not in head[start:i]:
            start = i + 1
    name = head[start:].strip()
    params = re.sub(r'\b(class|struct|enum|union)\s+', '', params)
    params = re.sub(r'\s+', '', params).replace('(void)', '()')
    params = params.split(')')[0] + ')' if params else ''
    return name, params


def obj_id(token):
    lib, _, obj = token.rpartition(':')
    return (lib, obj.lower())


def derive_order(catalog, ours):
    """Return {obj_id: anchor_rva} using the original address catalog."""
    names = undecorate(n for _, n, _ in ours)
    by_full, by_name = collections.defaultdict(set), collections.defaultdict(set)
    linkable = lambda o: o[0] == '' or o[0] in DIRECT
    for _, sym, tok in ours:
        o = obj_id(tok)
        if not linkable(o) or sym.startswith(('__ehhandler', '__unwindfunclet', '$')):
            continue
        name, params = qualified(names.get(sym, sym))
        by_full[name + params].add(o)
        by_name[name].add(o)
    file_obj = {o[1]: o for _, _, t in ours for o in [obj_id(t)] if o[0] == ''}

    rows = sorted(csv.DictReader(open(catalog, encoding='utf-8-sig'), delimiter='\t'),
                  key=lambda r: int(r['rva'], 16))
    owner, how = [], collections.Counter()
    for r in rows:
        o = None
        src = r['sources'].split(';')[0].strip()
        if src:
            f = re.sub(r':\d+$', '', src).split('/')[-1]
            if f.lower().endswith(('.cpp', '.c')):
                o = file_obj.get(f.rsplit('.', 1)[0].lower() + '.obj')
                how['source' if o else 'source-miss'] += 1
        if o is None:
            name, params = qualified(r['method'])
            for cand in (by_full.get(name + params), by_name.get(name)):
                if cand and len(cand) == 1:
                    o = next(iter(cand))
                    how['name'] += 1
                    break
        owner.append((int(r['rva'], 16), o))
    how['unassigned'] = sum(1 for _, o in owner if o is None)

    # Largest contiguous run (in bytes) of each object gives its position.
    best = {}
    i = 0
    while i < len(owner):
        j = i
        while j + 1 < len(owner) and owner[j + 1][1] == owner[i][1]:
            j += 1
        o = owner[i][1]
        end = owner[j + 1][0] if j + 1 < len(owner) else owner[j][0]
        size = end - owner[i][0]
        if o is not None and size > best.get(o, (-1, 0))[0]:
            best[o] = (size, owner[i][0])
        i = j + 1
    return {o: rva for o, (_, rva) in best.items()}, how


def link_rsp(buildlog):
    text = Path(buildlog).read_bytes().decode('latin-1')
    text = html.unescape(re.sub(r'<[^>]+>', '', text))
    blocks = re.findall(r'Creating temporary file "[^"]*\.rsp" with contents\s*\[(.*?)\]', text, re.S)
    rsp = next(b for b in blocks if '/OUT:' in b)
    tokens = [t.replace('"', '') for t in re.findall(r'(?:[^\s"]|"[^"]*")+', rsp)]
    drive = ROOT.drive  # devenv writes drive-relative paths such as \sa-mp\...
    return [drive + t if t.startswith('\\') else t for t in tokens]


def sections(data):
    e = struct.unpack_from('<I', data, 0x3c)[0]
    n = struct.unpack_from('<H', data, e + 6)[0]
    o = e + 24 + struct.unpack_from('<H', data, e + 20)[0]
    out = {}
    for k in range(n):
        name, vs, va, rs, ra = struct.unpack_from('<8sIIII', data, o + 40 * k)
        out[name.rstrip(b'\0').decode()] = (ra, vs, va)
    return out


def compare(ref, new, catalog, mappath, verbose=0):
    a, b = Path(ref).read_bytes(), Path(new).read_bytes()
    same = lambda x, y: sum(p == q for p, q in zip(x, y))
    print(f'file   {len(a):8d} vs {len(b):8d}  same offset {100 * same(a, b) / max(len(a), len(b)):6.2f}%')
    sa, sb = sections(a), sections(b)
    for k, (ra, vs, va) in sa.items():
        if k in sb:
            rb, vb, vab = sb[k]
            pct = 100 * same(a[ra:ra + vs], b[rb:rb + vb]) / max(vs, vb)
            print(f'{k:6s} {vs:8d} vs {vb:8d}  rva {va:#08x}/{vab:#08x}  same offset {pct:6.2f}%')
    # Functions that landed on their original RVA (unique-name matches only).
    ours = read_map(mappath)
    names = undecorate(n for _, n, _ in ours)
    where = collections.defaultdict(list)
    for rva, sym, tok in ours:
        n, p = qualified(names.get(sym, sym))
        where[n + p].append((rva, tok))
    rows = sorted(csv.DictReader(open(catalog, encoding='utf-8-sig'), delimiter='\t'),
                  key=lambda r: int(r['rva'], 16))
    hit = tried = rel = 0
    deltas = collections.defaultdict(collections.Counter)  # object -> Counter(ours - original)
    first = {}
    prev = None
    for r in rows:
        n, p = qualified(r['method'])
        got = where.get(n + p)
        if got and len(got) == 1:
            tried += 1
            orig = int(r['rva'], 16)
            rva, tok = got[0]
            hit += rva == orig
            rel += prev == rva - orig
            prev = rva - orig
            deltas[tok][rva - orig] += 1
            first.setdefault(tok, orig)
    print(f'functions at original RVA: {hit}/{tried} uniquely named')
    print(f'relatively aligned (same shift as previous matched function): {rel}/{tried} = {100 * rel / max(tried, 1):.1f}%')
    if verbose:
        print('objects in original order: dominant shift (ours - original), share of its functions')
        for tok in sorted(first, key=first.get)[:verbose]:
            d, c = deltas[tok].most_common(1)[0]
            print(f'  {first[tok]:#08x} {tok:40s} {d:+#9x}  {c}/{sum(deltas[tok].values())}')


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--config', default='Release DL')
    ap.add_argument('--catalog', default=str(ROOT.parents[1] / 'methods' / 'all.tsv'))
    ap.add_argument('--reference', default=str(ROOT.parents[1] / 'references' / 'samp.dll'))
    ap.add_argument('--imports', default='imports.json')
    ap.add_argument('--keep-libs', action='store_true', help='keep RakNet/lzma as libraries (order saco objects only)')
    ap.add_argument('--all-direct', action='store_true',
                    help='link every RakNet/lzma object, not only those the library link pulled in '
                         '(the original compiled these sources into the project)')
    args = ap.parse_args()

    cfg = args.config
    inter = ROOT / 'build' / 'intermediate' / cfg / 'saco'
    out_dir = ROOT / 'build' / 'binaries' / (cfg + ' ordered')
    out_dir.mkdir(parents=True, exist_ok=True)
    base_map = ROOT / 'build' / 'binaries' / cfg / 'samp.map'

    ours = read_map(base_map)
    extra = {}
    if args.all_direct and not args.keep_libs:
        pulled = {obj_id(t) for _, _, t in ours}
        env = vs_env()
        # RakNet only: the LZMA SDK's generic C names give false catalog matches,
        # and its unreferenced objects (7z, Xz, Ppmd...) are absent from the original.
        for lib, proj in (('RakNet', 'RakNet'),):
            for p in sorted((ROOT / 'build' / 'intermediate' / 'Release' / proj).glob('*.obj')):
                if (lib, p.name.lower()) in pulled:
                    continue
                t = subprocess.run(['dumpbin', '/symbols', str(p)], env=env, capture_output=True, text=True,
                                   errors='replace', shell=True).stdout
                syms = re.findall(r'SECT\w+\s+notype \(\)\s+External\s+\|\s+(\S+)', t)
                extra[(lib, p.name.lower())] = str(p)
                ours.extend((0, sym, f'{lib}:{p.name}') for sym in syms)
    anchors, how = derive_order(args.catalog, ours)
    print('catalog assignment:', dict(how))

    tokens = link_rsp(inter / 'BuildLog.htm')
    saco_objs = [t for t in tokens if t.lower().endswith('.obj')]
    options = [t for t in tokens if not t.lower().endswith('.obj')]

    objs = {('', Path(t).name.lower()): t for t in saco_objs}
    if not args.keep_libs:
        # Only the library members the normal link actually pulled in.
        pulled = {obj_id(t) for _, _, t in ours}
        for lib, proj in DIRECT.items():
            for p in sorted((ROOT / 'build' / 'intermediate' / 'Release' / proj).glob('*.obj')):
                if (lib, p.name.lower()) in pulled:
                    objs[(lib, p.name.lower())] = str(p)
        # Only extra objects whose functions the original actually contains.
        objs.update({o: t for o, t in extra.items() if o in anchors})
        options = [t for t in options if Path(t).name.lower() not in {l.lower() + '.lib' for l in DIRECT}]

    unplaced = [o for o in objs if o not in anchors]
    order = sorted((o for o in objs if o in anchors), key=lambda o: anchors[o]) + unplaced
    listing = [f'{anchors.get(o, 0):#08x} {o[0] + ":" if o[0] else ""}{o[1]}' for o in order]
    (out_dir / 'link-order.txt').write_text('\n'.join(listing) + '\n')
    print(f'objects: {len(order)} ({len(unplaced)} without catalog position, appended)')

    def retarget(t):
        # /PDB keeps the project's path: its length shapes the debug directory.
        for opt, name in (('/OUT:', 'samp.dll'), ('/MAP:', 'samp.map'), ('/IMPLIB:', 'samp.lib')):
            if t.upper().startswith(opt):
                return opt + str(out_dir / name)
        return t
    rsp = [retarget(t) for t in options] + [objs[o] for o in order]
    rsp_path = out_dir / 'link.rsp'
    rsp_path.write_text('\n'.join(f'"{t}"' for t in rsp) + '\n')

    r = subprocess.run([str(VC / 'Vc7' / 'bin' / 'link.exe'), f'@{rsp_path}', '/nologo'],
                       env=vs_env(), capture_output=True, text=True, errors='replace', cwd=ROOT / 'source')
    print((r.stdout + r.stderr).strip()[-2000:])
    if r.returncode:
        sys.exit(r.returncode)
    dll = out_dir / 'samp.dll'
    r = subprocess.run([sys.executable, str(ROOT / 'tools' / 'pe-match' / 'reorder_imports.py'), str(dll), args.imports],
                       capture_output=True, text=True)
    print(r.stdout.strip() or r.stderr.strip())
    r = subprocess.run([sys.executable, str(ROOT / 'tools' / 'pe-match' / 'stamp.py'), str(dll)],
                       capture_output=True, text=True)
    print(r.stdout.strip() or r.stderr.strip())
    compare(args.reference, dll, args.catalog, out_dir / 'samp.map', verbose=0)
    print('\nbaseline (devenv order):')
    compare(args.reference, ROOT / 'build' / 'binaries' / cfg / 'samp.dll', args.catalog, base_map)


if __name__ == '__main__':
    main()
