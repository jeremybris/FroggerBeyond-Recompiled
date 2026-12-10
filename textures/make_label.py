"""make_label.py <dumped atlas png> <out png>
Draws "Recomp Settings" in the style of the Options labels (fat rounded letters, green gloss, dark edge) over the
unused "Screen Adjustment" label of option_menu_xbox (atlas pixels x 0..400, y 48..96). The result is a texture pack
file: put it under textures/replace beside FroggerBeyond.exe, named as the dump names the atlas."""
import sys
from PIL import Image, ImageDraw, ImageFont, ImageFilter, ImageChops

TEXT, BOX, K = "Recomp Settings", (0, 48, 400, 96), 4   # K: drawn this many times larger, then reduced
W, H = (BOX[2] - BOX[0]) * K, (BOX[3] - BOX[1]) * K

def mask_for(size, fat):
    font = ImageFont.truetype("C:/Windows/Fonts/comicbd.ttf", size)
    m = Image.new("L", (W, H), 0)
    d = ImageDraw.Draw(m)
    l, t, r, b = d.textbbox((0, 0), TEXT, font=font, stroke_width=fat)
    d.text((6 * K - l, (H - (b - t)) // 2 - t), TEXT, font=font, fill=255, stroke_width=fat, stroke_fill=255)
    return m, (r - l, b - t)

size = 200
while True:   # the largest size that fits with room for the edge
    fat = max(1, size // 30)
    m, (tw, th) = mask_for(size, fat)
    if tw <= W - 12 * K and th <= H - 4 * K: break
    size -= 2
m = m.filter(ImageFilter.GaussianBlur(K * 0.6)).point(lambda v: 255 if v > 120 else 0)   # rounded corners

edge = m.filter(ImageFilter.MaxFilter(2 * K + 1))                    # the dark edge around the letters
# body: green, yellower towards the bottom
body = Image.new("RGB", (W, H))
bp = body.load()
ys = [y for y in range(H) if m.crop((0, y, W, y + 1)).getbbox()]
y0, y1 = ys[0], ys[-1]
for y in range(H):
    t = min(1.0, max(0.0, (y - y0) / max(1, y1 - y0)))
    c = (int(20 + 100 * t * t), int(245 - 20 * t), int(25 - 22 * t))
    for x in range(W): bp[x, y] = c
# shade: darker towards the letters' lower right edge, gloss along the upper left
inner = m.filter(ImageFilter.MinFilter(2 * K + 1))
shade = ImageChops.subtract(m, ImageChops.offset(inner, -K, -K)).filter(ImageFilter.GaussianBlur(K * 1.2))
body = Image.composite(Image.new("RGB", (W, H), (30, 170, 0)), body, shade.point(lambda v: int(v * 0.35)))
gloss = ImageChops.offset(m.filter(ImageFilter.MinFilter(2 * (2 * K) + 1)), -K // 2, -K)
gloss = ImageChops.multiply(gloss, m).filter(ImageFilter.GaussianBlur(K * 0.7))
top = Image.new("L", (W, H), 0)
tp = top.load()
for y in range(H):
    v = int(255 * max(0.0, 1 - (y - y0) / (0.75 * max(1, y1 - y0))))
    for x in range(W): tp[x, y] = v
gloss = ImageChops.multiply(gloss, top)
body = Image.composite(Image.new("RGB", (W, H), (240, 255, 225)), body, gloss.point(lambda v: int(v * 0.7)))

out = Image.new("RGBA", (W, H), (0, 0, 0, 0))
out.paste(Image.new("RGBA", (W, H), (16, 44, 30, 255)), (0, 0), edge)
out.paste(body, (0, 0), m)
out = out.resize((W // K, H // K), Image.LANCZOS)

atlas = Image.open(sys.argv[1]).convert("RGBA")
atlas.paste(Image.new("RGBA", (BOX[2] - BOX[0], BOX[3] - BOX[1]), atlas.getpixel((2, 2))), BOX[:2])  # the old label out
atlas.alpha_composite(out, BOX[:2])
atlas.save(sys.argv[2])
print("font size", size // K, "text", tw // K, "x", th // K)
