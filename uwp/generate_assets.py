"""Build the Xbox and Store PNG tiles from the launcher's shared RGBA emblem."""
from pathlib import Path
import struct
import zlib

ROOT = Path(__file__).parent
SIDE = 320


def chunk(kind, data):
    return struct.pack('!I', len(data)) + kind + data + struct.pack('!I', zlib.crc32(kind + data))


def tile(rgba, size):
    rows = bytearray()
    for y in range(size):
        rows.append(0)
        for x in range(size):
            # Area average in premultiplied alpha so transparent edges stay clean.
            left, top = x * SIDE // size, y * SIDE // size
            right, bottom = (x + 1) * SIDE // size, (y + 1) * SIDE // size
            total = [0, 0, 0]
            alpha = 0
            for sy in range(top, bottom):
                for sx in range(left, right):
                    i = 4 * (sy * SIDE + sx)
                    a = rgba[i + 3]
                    alpha += a
                    for channel in range(3):
                        total[channel] += rgba[i + channel] * a
            rows.extend(c // alpha if alpha else 0 for c in total)
            rows.append(alpha // ((right - left) * (bottom - top)))
    return (b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('!IIBBBBB', size, size, 8, 6, 0, 0, 0))
            + chunk(b'IDAT', zlib.compress(rows, 9)) + chunk(b'IEND', b''))


if __name__ == '__main__':
    directory = ROOT / 'Assets'
    directory.mkdir(exist_ok=True)
    rgba = zlib.decompress((ROOT / 'branding' / 'mark.rgba.z').read_bytes())
    if len(rgba) != SIDE * SIDE * 4:
        raise ValueError('Invalid emblem dimensions')
    for name, size in [('StoreLogo', 50), ('Square150x150Logo', 150), ('Square44x44Logo', 44),
                       ('Square150x150Logo.scale-200', 300), ('Square44x44Logo.scale-200', 88)]:
        (directory / (name + '.png')).write_bytes(tile(rgba, size))
