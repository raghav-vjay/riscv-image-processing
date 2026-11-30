"""Build the README filter gallery by running the real C filters (src/filters.c) via host_demo.

Usage: make demo && python3 host-demo/make_gallery.py INPUT.png OUTPUT.png [WIDTH]
Every panel except "Original" is the byte-for-byte output of ./host_demo.
"""
import subprocess, sys, tempfile, os
from PIL import Image, ImageDraw, ImageFont

PANELS = [
    ("Original", []),
    ("Gaussian blur 5x5 (4)", [4]),
    ("Sobel 3x3 (3)", [3]),
    ("Gray emboss 3x3 (2)", [2]),
    ("Photo enhance (11+1)", [11, 1]),
    ("Edge detection (0+3+10)", [0, 3, 10]),
    ("Manga (3+10)", [3, 10]),
    ("Neon sketch (11+3)", [11, 3]),
]

def run(img, chain, tmp):
    if not chain:
        return img
    w, h = img.size
    src, dst = os.path.join(tmp, "in.rgb"), os.path.join(tmp, "out.rgb")
    with open(src, "wb") as f:
        f.write(img.tobytes())
    subprocess.run(["./host_demo", src, dst, str(w), str(h), *map(str, chain)], check=True)
    with open(dst, "rb") as f:
        return Image.frombytes("RGB", (w, h), f.read())

def main():
    inp, outp = sys.argv[1], sys.argv[2]
    width = int(sys.argv[3]) if len(sys.argv) > 3 else 360
    img = Image.open(inp).convert("RGB")
    img = img.resize((width, round(img.height * width / img.width)), Image.LANCZOS)
    w, h = img.size
    cols, label, pad = 4, 28, 6
    rows = (len(PANELS) + cols - 1) // cols
    sheet = Image.new("RGB", (cols * (w + pad) + pad, rows * (h + label + pad) + pad), "white")
    draw = ImageDraw.Draw(sheet)
    try:
        font = ImageFont.truetype("DejaVuSans.ttf", 17)
    except OSError:
        font = ImageFont.load_default()
    with tempfile.TemporaryDirectory() as tmp:
        for i, (name, chain) in enumerate(PANELS):
            x = pad + (i % cols) * (w + pad)
            y = pad + (i // cols) * (h + label + pad)
            draw.text((x, y + 4), name, fill="black", font=font)
            sheet.paste(run(img, chain, tmp), (x, y + label))
    sheet.save(outp)

if __name__ == "__main__":
    main()
