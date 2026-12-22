"""Generate build/ninja/build.ninja for the saco project (samp.dll) from source/saco.vcproj.

    python tools/build/ninja_gen.py [--config "Release DL"] [--pch]

Then build with tools/build/build.cmd (sets up the VS.NET 2003 environment and runs ninja).
Every source is its own compile edge with the same flags devenv uses, so ninja runs them
in parallel and rebuilds only what changed (header deps via /showIncludes). Each object
gets its own /Fd: cl 7.1 cannot share one PDB between parallel processes.
"""
from pathlib import Path
import argparse
import os
import xml.etree.ElementTree as ET

ROOT = Path(os.path.abspath(__file__)).parents[2]
VC = r'C:\Program Files (x86)\Microsoft Visual Studio .NET 2003'


def parse_tool(el):
    return dict(el.attrib) if el is not None else {}


def merge_list(base, over, sep=';'):
    """vcproj list properties: file-level values extend the inherited ones unless $(NoInherit)."""
    if over is None:
        return [x for x in (base or '').split(sep) if x]
    items = [x for x in over.split(sep) if x]
    if '$(NoInherit)' in items:
        return [x for x in items if x != '$(NoInherit)']
    return [x for x in (base or '').split(sep) if x] + items


def cl_flags(t):
    """Flags in the order devenv 7.1 writes them into its response files."""
    f = []
    opt = t.get('Optimization', '0')
    f += {'0': ['/Od'], '1': ['/O1'], '2': ['/O2'], '3': ['/Ox'], '4': []}[opt]
    if t.get('GlobalOptimizations') == 'TRUE':
        f.append('/Og')
    ife = t.get('InlineFunctionExpansion')
    if ife is not None:
        f.append('/Ob' + ife)
    if t.get('EnableIntrinsicFunctions') == 'TRUE':
        f.append('/Oi')
    f += {'1': ['/Ot'], '2': ['/Os']}.get(t.get('FavorSizeOrSpeed', '0'), [])
    if t.get('OmitFramePointers') == 'TRUE':
        f.append('/Oy')
    if t.get('AdditionalOptions'):
        f += t['AdditionalOptions'].split()
    for inc in t['_includes']:
        f.append('/I "%s"' % inc.replace('&quot;', '').strip('"'))
    for d in t['_defines']:
        f.append('/D "%s"' % d)
    if t.get('StringPooling') == 'TRUE':
        f.append('/GF')
    if t.get('ExceptionHandling') == 'TRUE':
        f.append('/EHsc')
    f += {'0': ['/MT'], '1': ['/MTd'], '2': ['/MD'], '3': ['/MDd']}[t.get('RuntimeLibrary', '0')]
    sma = t.get('StructMemberAlignment')
    if sma and sma != '0':
        f.append('/Zp' + {'1': '1', '2': '2', '3': '4', '4': '8', '5': '16'}[sma])
    if t.get('BufferSecurityCheck') == 'TRUE':
        f.append('/GS')
    if t.get('EnableFunctionLevelLinking') == 'TRUE':
        f.append('/Gy')
    if t.get('RuntimeTypeInfo') == 'TRUE':
        f.append('/GR')
    if t.get('WarningLevel', '3') != '0':
        f.append('/W' + t.get('WarningLevel', '3'))
    else:
        f.append('/W0')
    f.append('/c')
    f += {'1': ['/Z7'], '2': ['/Zd'], '3': ['/Zi'], '4': ['/ZI']}.get(t.get('DebugInformationFormat', '0'), [])
    if t.get('CompileAs') == '1':
        f.append('/TC')
    elif t.get('CompileAs') == '2':
        f.append('/TP')
    for fi in t['_forced']:
        f.append('/FI"%s"' % fi)
    return f


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--config', default='Release DL')
    ap.add_argument('--pch', action='store_true', help='use a precompiled dxstdafx.h for sources that force-include it')
    ap.add_argument('--z7', action='store_true', help='debug info in the objects (/Z7) instead of per-object pdbs')
    args = ap.parse_args()

    proj = ROOT / 'source' / 'saco.vcproj'
    data = proj.read_bytes()
    cvs = os.environ.get('SAMP_CVS')  # e.g. C:\sampcvs\main, with ttmath in it
    tc = os.environ.get('SAMP_TOOLCHAIN')
    if tc:
        # headers and libs from a local copy: cl 7.1 is very slow at file lookups under Program Files
        dx = b'C:\\Program Files (x86)\\Microsoft DirectX 9.0 SDK (April 2005)'
        data = data.replace(dx + b'\\Include', tc.encode() + b'\\inc\\dx').replace(dx + b'\\Lib\\x86', tc.encode() + b'\\lib\\dx')
    tree = ET.fromstring(data)
    cfgname = args.config + '|Win32'
    cfg = next(c for c in tree.iter('Configuration') if c.get('Name') == cfgname)
    tools = {t.get('Name'): t for t in cfg.findall('Tool')}
    base = parse_tool(tools['VCCLCompilerTool'])
    link = parse_tool(tools['VCLinkerTool'])
    rc = parse_tool(tools.get('VCResourceCompilerTool'))

    out = ROOT / 'build' / 'ninja'
    obj_dir = out / 'obj'
    bin_dir = out / 'bin'
    for d in (obj_dir, bin_dir):
        d.mkdir(parents=True, exist_ok=True)

    sources, objs, resources = [], [], []
    for fel in tree.iter('File'):
        rel = fel.get('RelativePath')
        low = rel.lower()
        if not low.endswith(('.cpp', '.c', '.rc')):
            continue
        fc = next((c for c in fel.findall('FileConfiguration') if c.get('Name') == cfgname), None)
        if fc is not None and fc.get('ExcludedFromBuild') == 'TRUE':
            continue
        if low.endswith('.rc'):
            resources.append(rel)
            continue
        over = parse_tool(fc.find('Tool')) if fc is not None else {}
        t = dict(base)
        t.update({k: v for k, v in over.items() if k not in ('PreprocessorDefinitions', 'ForcedIncludeFiles', 'AdditionalIncludeDirectories')})
        t['_includes'] = merge_list(base.get('AdditionalIncludeDirectories'), over.get('AdditionalIncludeDirectories'))
        if cvs:
            # ttmath's assert __FILE__ strings end up in samp.dll: read it through the original tree path
            t['_includes'] = [cvs + '\\ttmath' if i.rstrip('\\') == '..\\third-party\\ttmath\\ttmath' else i for i in t['_includes']]
        defs = merge_list(base.get('PreprocessorDefinitions'), over.get('PreprocessorDefinitions'))
        t['_defines'] = defs + ['_WINDLL']  # ConfigurationType=2 (dll)
        t['_forced'] = merge_list(base.get('ForcedIncludeFiles'), over.get('ForcedIncludeFiles'))
        sources.append((rel, t))

    def obj_name(rel):
        return Path(rel.replace('\\', '/')).stem + '.obj'

    names = [obj_name(r) for r, _ in sources]
    dup = {n for n in names if names.count(n) > 1}
    assert not dup, dup

    src_dir = ROOT / 'source'
    lines = [
        '# generated by tools/build/ninja_gen.py, do not edit',
        'ninja_required_version = 1.10',
        'msvc_deps_prefix = Note: including file:',
        'builddir = %s' % out.as_posix(),
        '',
        'rule cc',
        '  command = cl.exe /nologo /showIncludes $flags /Fo$out /Fd$pdb $in',
        '  deps = msvc',
        '  description = cc $in',
        '',
        # compile, then put the functions of the object in the original order
        'rule cco',
        '  command = cmd /c cl.exe /nologo /showIncludes $flags /Fo$out /Fd$pdb $in && python %s $out $order' % (ROOT / 'tools/pe-match/objorder.py').as_posix(),
        '  deps = msvc',
        '  description = cc $in',
        '',
        'rule rc',
        '  command = rc.exe $flags /fo$out $in',
        '  description = rc $in',
        '',
        'rule wsock',
        '  command = python %s $out "%s\\Vc7\\bin\\lib.exe"' % ((ROOT / 'tools/pe-match/make_wsock.py').as_posix(), VC),
        '  description = wsock $out',
        '',
        'rule link',
        '  command = cmd /c link.exe /nologo @$out.rsp && python %s $out' % (ROOT / 'tools/build/postlink.py').as_posix(),
        '  rspfile = $out.rsp',
        '  rspfile_content = $flags $objs',
        '  description = link $out',
        '',
    ]

    pch = obj_dir / 'dxstdafx.pch'
    pch_users = set()
    if args.pch:
        # create from dxstdafx.cpp, use it in every source that force-includes dxstdafx.h
        creator = next(r for r, _ in sources if r.lower().endswith('dxstdafx.cpp'))
        for rel, t in sources:
            if t['_forced'] and t['_forced'][-1].lower() == 'dxstdafx.h' and rel != creator:
                pch_users.add(rel)

    for rel, t in sources:
        o = obj_dir / obj_name(rel)
        flags = cl_flags(t)
        if args.z7:
            flags = ['/Z7' if f == '/Zi' else f for f in flags]
        extra_dep = ''
        if args.pch:
            if rel.lower().endswith('dxstdafx.cpp'):
                flags.append('/Yc"dxstdafx.h" /Fp"%s"' % pch)
                lines.append('build %s %s: cc %s' % (o.as_posix().replace(':', '$:'), pch.as_posix().replace(':', '$:'), rel.replace('\\', '/')))
                lines.append('  flags = %s' % ' '.join(flags))
                lines.append('  pdb = %s' % (obj_dir / 'vc70.pdb').as_posix())
                objs.append(o)
                continue
            if rel in pch_users:
                flags.append('/Yu"dxstdafx.h" /Fp"%s"' % pch)
                extra_dep = ' | ' + pch.as_posix().replace(':', '$:')
        order = ROOT / 'tools' / 'pe-match' / 'order' / (o.stem + '.txt')
        rule = 'cc'
        if order.is_file():
            rule = 'cco'
            extra_dep = (extra_dep or ' |') + ' %s %s' % (order.as_posix().replace(':', '$:'), (ROOT / 'tools/pe-match/objorder.py').as_posix().replace(':', '$:'))
        lines.append('build %s: %s %s%s' % (o.as_posix().replace(':', '$:'), rule, rel.replace('\\', '/'), extra_dep))
        if rule == 'cco':
            lines.append('  order = %s' % order.as_posix())
        lines.append('  flags = %s' % ' '.join(flags))
        # with a pch the users must share the creator's PDB (type info lives there): serialise via pool
        if args.pch and rel in pch_users and not args.z7:
            lines.append('  pdb = %s' % (obj_dir / 'vc70.pdb').as_posix())
            lines.append('  pool = pdb')
        else:
            lines.append('  pdb = %s' % o.with_suffix('.pdb').as_posix())
        objs.append(o)
    if args.pch:
        lines[1:1] = ['pool pdb', '  depth = 1', '']

    res = []
    for r in resources:
        o = obj_dir / (Path(r.replace('\\', '/')).stem + '.res')
        incs = ' '.join('/i "%s"' % i for i in (rc.get('AdditionalIncludeDirectories') or '').split(';') if i)
        defs = ' '.join('/d "%s"' % d for d in (rc.get('PreprocessorDefinitions') or '').split(';') if d)
        lines.append('build %s: rc %s' % (o.as_posix().replace(':', '$:'), r.replace('\\', '/')))
        lines.append('  flags = %s /l 0x%x %s' % (defs, int(rc.get('Culture', '1033')), incs))
        res.append(o)

    wsock = obj_dir / 'wsock-exact.lib'
    lines.append('build %s: wsock' % wsock.as_posix().replace(':', '$:'))

    # link options as devenv emits them
    dll = bin_dir / 'samp.dll'
    libdirs = [d.replace('$(SolutionDir)', str(ROOT) + '\\').replace('&quot;', '').strip('"')
               for d in link.get('AdditionalLibraryDirectories', '').split(';') if d]
    deps = []
    for d in link.get('AdditionalDependencies', '').replace('&quot;', '"').split(' '):
        if not d:
            continue
        d = d.strip('"').replace('$(IntDir)\\', str(obj_dir) + '\\').replace('$(IntDir)', str(obj_dir))
        deps.append('"%s"' % d)
    lflags = ['/OUT:"%s"' % dll, '/INCREMENTAL:NO' if link.get('LinkIncremental') == '1' else '/INCREMENTAL']
    lflags += ['/LIBPATH:"%s"' % d for d in libdirs]
    lflags += ['/DLL']  # ConfigurationType=2
    if link.get('GenerateDebugInformation') == 'TRUE':
        lflags += ['/DEBUG', '/PDB:"%s"' % link['ProgramDatabaseFile']]
    if link.get('GenerateMapFile') == 'TRUE':
        lflags += ['/MAP:"%s"' % (bin_dir / 'samp.map')]
    lflags += ['/SUBSYSTEM:WINDOWS'] if link.get('SubSystem') == '2' else []
    lflags += ['/OPT:NOREF'] if link.get('OptimizeReferences') == '1' else (['/OPT:REF'] if link.get('OptimizeReferences') == '2' else [])
    lflags += ['/OPT:NOICF'] if link.get('EnableCOMDATFolding') == '1' else (['/OPT:ICF'] if link.get('EnableCOMDATFolding') == '2' else [])
    if link.get('SetChecksum') == 'TRUE':
        lflags.append('/RELEASE')
    lflags += ['/IMPLIB:"%s"' % (bin_dir / 'samp.lib')]
    lflags += ['/MACHINE:X86'] if link.get('TargetMachine') == '1' else []
    if link.get('AdditionalOptions'):
        lflags += link['AdditionalOptions'].split()
    lflags += deps

    allin = objs + res
    # prebuilt project libraries: relink when one is rebuilt
    libs = list(dict.fromkeys(Path(d) / dep.strip('"') for dep in deps for d in libdirs if (Path(d) / dep.strip('"')).is_file() and Path(d) / dep.strip('"') != wsock))
    lines.append('build %s: link %s | %s' % (
        dll.as_posix().replace(':', '$:'),
        ' '.join(o.as_posix().replace(':', '$:') for o in allin),
        ' '.join(x.as_posix().replace(':', '$:').replace(' ', '$ ') for x in [wsock] + libs)))
    lines.append('  flags = %s' % ' '.join(lflags))
    lines.append('  objs = %s' % ' '.join('"%s"' % o for o in allin))
    lines.append('')
    lines.append('default %s' % dll.as_posix().replace(':', '$:'))

    (out / 'build.ninja').write_text('\n'.join(lines) + '\n')
    print('wrote', out / 'build.ninja', '-', len(sources), 'sources', '(pch)' if args.pch else '', '(z7)' if args.z7 else '')


if __name__ == '__main__':
    main()
