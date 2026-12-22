"""Set the link timestamp and PDB signature recorded in stamp.json, then fix the checksum.

    python tools/pe-match/stamp.py <dll> [stamp.json]

VC7.1 link always writes the current time and a fresh PDB GUID. Everything
else in the image comes from the build; this only rewrites those fields:
FILE_HEADER.TimeDateStamp, each debug directory TimeDateStamp, the RSDS GUID
and age, the Rich header (tool versions and object counts of the original
libraries) with the header offset that follows from it, VirtualSize of .reloc (link counts a few fixups more than it
writes), and the optional-header checksum (when /RELEASE set one).
No code or data is touched: those have to come out of the build.
The matching .pdb is not rewritten.
"""
from pathlib import Path
import json
import struct
import sys
import pefile

dll = Path(sys.argv[1])
cfg = Path(sys.argv[2]) if len(sys.argv) > 2 else Path(__file__).with_name('stamp.json')
meta = json.loads(cfg.read_text())
ts = int(meta['timestamp'], 16)
sig = bytes.fromhex(meta['pdb_signature'])
age = int(meta['pdb_age'])

image = bytearray(dll.read_bytes())

# link derives the gap in front of the PE header from the Rich key, so it moves with the object counts
old = struct.unpack_from('<I', image, 0x3c)[0]
new = 0x80 + ((int(meta['rich_key'], 16) >> 5) % 3 + len(meta['rich'])) * 8 + 0x20
nsec, optsize = struct.unpack_from('<H', image, old + 6)[0], struct.unpack_from('<H', image, old + 20)[0]
size = 24 + optsize + 40 * nsec
headers = bytes(image[old:old + size])
if any(image[old + size:max(old, new) + size]):
    sys.exit('stamp: no room to move the PE header')
image[min(old, new):max(old, new) + size] = bytes(abs(new - old) + size)
image[new:new + size] = headers
struct.pack_into('<I', image, 0x3c, new)
pe = pefile.PE(data=bytes(image))
struct.pack_into('<I', image, pe.FILE_HEADER.get_field_absolute_offset('TimeDateStamp'), ts)
for d in getattr(pe, 'DIRECTORY_ENTRY_DEBUG', []):
    struct.pack_into('<I', image, d.struct.get_field_absolute_offset('TimeDateStamp'), ts)
    off = d.struct.PointerToRawData
    if image[off:off + 4] == b'RSDS':
        image[off + 4:off + 20] = sig
        struct.pack_into('<I', image, off + 20, age)
key = int(meta['rich_key'], 16)
words = [0x536e6144, 0, 0, 0]  # "DanS"
for product, build, count in meta['rich']:
    words += [product << 16 | build, count]
rich = b''.join(struct.pack('<I', w ^ key) for w in words) + b'Rich' + struct.pack('<I', key)
start = 0x80
if start + len(rich) > pe.DOS_HEADER.e_lfanew or b'Rich' not in image[start:old]:
    sys.exit('stamp: no room for the rich header')
image[start:pe.DOS_HEADER.e_lfanew] = rich.ljust(pe.DOS_HEADER.e_lfanew - start, b'\0')
for s in pe.sections:
    if s.Name.rstrip(b'\0') == b'.reloc':
        size = int(meta['reloc_virtual_size'], 16)
        if not 0 <= size - s.Misc_VirtualSize < 0x100:
            sys.exit('stamp: .reloc has size %#x' % s.Misc_VirtualSize)
        struct.pack_into('<I', image, s.get_field_absolute_offset('Misc_VirtualSize'), size)
if pe.OPTIONAL_HEADER.CheckSum:
    fixed = pefile.PE(data=bytes(image))
    struct.pack_into('<I', image, pe.OPTIONAL_HEADER.get_field_absolute_offset('CheckSum'), fixed.generate_checksum())
dll.write_bytes(image)
print(f'stamped {dll.name}: time {ts:#x}, pdb age {age}')
