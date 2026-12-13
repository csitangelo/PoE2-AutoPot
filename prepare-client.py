"""Generate the C byte include from a locally obtained native x64 ViGEmClient DLL."""
import argparse
import hashlib
import struct
from pathlib import Path

p = argparse.ArgumentParser(description=__doc__)
p.add_argument('dll', type=Path)
args = p.parse_args()
data = args.dll.read_bytes()
if len(data) < 64 or data[:2] != b'MZ':
    p.error('Expected a Windows PE DLL')
pe = struct.unpack_from('<I', data, 0x3c)[0]
if pe + 26 > len(data) or data[pe:pe+4] != b'PE\0\0':
    p.error('Invalid PE header')
if struct.unpack_from('<H', data, pe+4)[0] != 0x8664 or not struct.unpack_from('<H', data, pe+22)[0] & 0x2000:
    p.error('Expected a native x64 DLL')
out = Path(__file__).resolve().parent / 'src' / 'embedded_vigem.inc'
out.write_text(',\n'.join(','.join(str(b) for b in data[i:i+32]) for i in range(0,len(data),32))+'\n', encoding='ascii')
print(f'Generated {out.name}; SHA-256 {hashlib.sha256(data).hexdigest()}')
print('PE validation does not authenticate the library or verify its exports.')
