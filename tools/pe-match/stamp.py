"""Set the link time and the PDB signature recorded in stamp.json, then fix the checksum.

    python tools/pe-match/stamp.py <dll> [stamp.json]

VC7.1 link always writes the current time and a fresh PDB GUID, so these can never come out of the
build. Only they are rewritten: FILE_HEADER.TimeDateStamp, the TimeDateStamp of each debug directory,
the RSDS GUID and age, and the optional-header checksum that covers them (when /RELEASE set one).
Everything else, the Rich header included, has to come out of the build.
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
pe = pefile.PE(data=bytes(image))
struct.pack_into('<I', image, pe.FILE_HEADER.get_field_absolute_offset('TimeDateStamp'), ts)
for d in getattr(pe, 'DIRECTORY_ENTRY_DEBUG', []):
    struct.pack_into('<I', image, d.struct.get_field_absolute_offset('TimeDateStamp'), ts)
    off = d.struct.PointerToRawData
    if image[off:off + 4] == b'RSDS':
        image[off + 4:off + 20] = sig
        struct.pack_into('<I', image, off + 20, age)
if pe.OPTIONAL_HEADER.CheckSum:
    fixed = pefile.PE(data=bytes(image))
    struct.pack_into('<I', image, pe.OPTIONAL_HEADER.get_field_absolute_offset('CheckSum'), fixed.generate_checksum())
dll.write_bytes(image)
print(f'stamped {dll.name}: time {ts:#x}, pdb age {age}')
