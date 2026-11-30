"""Chapter 29's look check, not part of the game: puts pictures side by
side, each scaled to the same height, under a strip naming each, the
references first and main as it is now last, into one PNG.

python pair.py <out.png> <height> <picture> <label> [<picture> <label>]...
python pair.py --zoom <out.png> <picture> <x> <y> <w> <h> <times>
"""
import sys
from PIL import Image, ImageDraw, ImageFont

if sys.argv[1] == "--zoom":
    out, src = sys.argv[2], sys.argv[3]
    x, y, w, h, times = (int(v) for v in sys.argv[4:9])
    img = Image.open(src).convert("RGB").crop((x, y, x + w, y + h))
    img.resize((w * times, h * times), Image.NEAREST).save(out, optimize=True)
    sys.exit(0)

out, height = sys.argv[1], int(sys.argv[2])
pairs = sys.argv[3:]
pictures = []
for i in range(0, len(pairs), 2):
    img = Image.open(pairs[i]).convert("RGB")
    if img.height != height:
        img = img.resize((round(img.width * height / img.height), height),
                         Image.LANCZOS)
    pictures.append((img, pairs[i + 1]))
gap, strip = 16, 44
w = sum(p.width for p, _ in pictures) + gap * (len(pictures) - 1)
h = height + strip
sheet = Image.new("RGB", (w, h), (24, 22, 26))
draw = ImageDraw.Draw(sheet)
try:
    font = ImageFont.truetype("C:/Windows/Fonts/segoeuib.ttf", 26)
except OSError:
    font = ImageFont.load_default()
x = 0
for img, label in pictures:
    sheet.paste(img, (x, strip))
    draw.text((x + 12, 8), label, fill=(236, 214, 160), font=font)
    x += img.width + gap
sheet.save(out, optimize=True)
