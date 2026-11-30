"""Generate deterministic, original preview tiles using only the Python stdlib."""
from pathlib import Path
import struct
import zlib

def chunk(kind, data):
    return struct.pack('!I', len(data)) + kind + data + struct.pack('!I', zlib.crc32(kind + data))

def tile(size):
    rows = []
    # Pixel-letter O/B monogram; no third-party game artwork.
    glyph = ['011101110', '110111101', '110111110', '110111101', '011101110']
    scale = max(1, size // 14)
    left, top = (size - 9 * scale) // 2, (size - 5 * scale) // 2
    for y in range(size):
        row = bytearray([0])
        for x in range(size):
            gx, gy = (x-left)//scale, (y-top)//scale
            lit = 0 <= gx < 9 and 0 <= gy < 5 and glyph[gy][gx] == '1'
            row.extend((76, 210, 170) if lit else (24, 34, 53))
        rows.append(bytes(row))
    return (b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('!IIBBBBB', size, size, 8, 2, 0, 0, 0))
            + chunk(b'IDAT', zlib.compress(b''.join(rows))) + chunk(b'IEND', b''))

if __name__ == '__main__':
    directory = Path(__file__).parent / 'Assets'
    directory.mkdir(exist_ok=True)
    for name, size in [('StoreLogo', 50), ('Square150x150Logo', 150), ('Square44x44Logo', 44)]:
        (directory / (name + '.png')).write_bytes(tile(size))
