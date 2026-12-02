"""Regenerate the launcher atlas from DejaVu Sans Bold (Pillow, font path argument)."""
import sys
import zlib
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

out = Path(__file__).parent
font = ImageFont.truetype(sys.argv[1], 32, layout_engine=ImageFont.Layout.BASIC)
image = Image.new("L", (16 * 40, 14 * 44))
draw = ImageDraw.Draw(image)
widths = []
for i in range(224):
    char = chr(i + 32)
    draw.text((i % 16 * 40 + 2, i // 16 * 44), char, font=font, fill=255)
    widths.append(str(round(font.getlength(char))))
(out / "atlas.z").write_bytes(zlib.compress(image.tobytes(), 9))
(out / "widths.inc").write_text(", ".join(widths) + "\n")
