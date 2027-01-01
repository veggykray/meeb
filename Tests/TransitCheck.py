"""Verify the binary layout consumed by FTransitKit independently of Blender."""
from pathlib import Path
import math
import struct
import zlib
root = Path(__file__).resolve().parents[1]
for part in ('Cassette', 'Gallery', 'Rotor', 'Orbit'):
    data = (root / 'Content' / 'Transit' / (part+'.ptm')).read_bytes()
    tag, size = struct.unpack_from('<4sI', data)
    assert tag == b'PT07' and 8 < size < 8000000
    raw = zlib.decompress(data[8:])
    assert len(raw) == size
    count, total = struct.unpack_from('<II', raw)
    assert 0 < count < 65536 and 0 < total < 900000 and total % 3 == 0
    end = 8 + count * 21
    assert len(raw) == end + 2 * total
    indices = struct.unpack_from('<%dH'%total, raw, end)
    assert max(indices) < count
    spacing = []
    for v in struct.iter_unpack('<3f3b6B',raw[8:end]):
        x,y,z,nx,ny,nz,*surface = v
        assert math.hypot(x,y,z) < 5000
        assert 125 < math.hypot(nx,ny,nz) < 129
        spacing.append(math.hypot(y,z))
        if part in ('Gallery','Cassette'):
            assert -.001 <= x <= 20.001 and 29 <= spacing[-1] < 32
        if part == 'Orbit':
            assert spacing[-1] > 300
    if part == 'Rotor':
        assert 28 < max(spacing) < 29.5
    print(part, count, 'vertices,',total//3,'triangles')
