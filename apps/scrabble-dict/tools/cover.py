"""Draw the Library cover: uv run --no-project --with pillow python tools/cover.py"""
from pathlib import Path
from PIL import Image, ImageDraw, ImageFilter, ImageFont

ROOT = Path(__file__).resolve().parent.parent
K = 2  # draw at twice the size, then downscale for smooth edges
W, H = 600 * K, 900 * K


def font(size):
    return ImageFont.truetype(str(ROOT / "assets/IBMPlexSans-Bold.ttf"), size * K)


def box(*values):
    return tuple(v * K for v in values)


cover = Image.new("RGB", (W, H), "#0b4f4a")
draw = ImageDraw.Draw(cover)
# A faint board grid with a few coloured squares.
step = 75 * K
bonus = {(0, 0): "#b8433a", (7, 0): "#b8433a", (2, 1): "#2f7fb5", (5, 1): "#2f7fb5",
         (0, 8): "#d9775f", (7, 8): "#d9775f", (1, 11): "#2f7fb5", (6, 11): "#2f7fb5"}
for col in range(8):
    for row in range(12):
        draw.rectangle((col * step + 3 * K, row * step + 3 * K, (col + 1) * step - 3 * K,
                        (row + 1) * step - 3 * K), fill=bonus.get((col, row), "#10605a"))


def tile(letter, points, size, angle, centre):
    pad = 30
    layer = Image.new("RGBA", box(size + 2 * pad, size + 2 * pad))
    d = ImageDraw.Draw(layer)
    d.rounded_rectangle(box(pad, pad + 14, pad + size, pad + size + 14), 28 * K, fill="#b98a45")
    d.rounded_rectangle(box(pad, pad, pad + size, pad + size), 28 * K, fill="#f6dfae")
    d.text(box(pad + size * 0.46, pad + size * 0.48), letter, font=font(int(size * 0.66)),
           fill="#231a10", anchor="mm")
    d.text(box(pad + size - 34, pad + size - 34), str(points), font=font(int(size * 0.17)),
           fill="#231a10", anchor="mm")
    layer = layer.rotate(angle, Image.BICUBIC, expand=True)
    at = (centre[0] * K - layer.width // 2, centre[1] * K - layer.height // 2)
    shadow = Image.new("RGBA", layer.size, (0, 0, 0, 0))
    shadow.putalpha(layer.getchannel("A").point(lambda a: a * 2 // 5))
    shadow = shadow.filter(ImageFilter.GaussianBlur(10 * K))
    cover.paste(shadow, (at[0] + 10 * K, at[1] + 24 * K), shadow)
    cover.paste(layer, at, layer)


tile("S", 1, 236, 9, (178, 212))
tile("D", 2, 236, -8, (424, 374))

# Magnifying glass over the lower tile.
glass = Image.new("RGBA", (W, H))
g = ImageDraw.Draw(glass)
g.line(box(330, 540, 470, 655), fill="#231a10", width=54 * K)
g.ellipse(box(443, 628, 497, 682), fill="#231a10")
g.ellipse(box(118, 370, 374, 626), fill=(214, 238, 244, 255), outline="#f2b233", width=26 * K)
g.text(box(246, 494), "Q", font=font(150), fill="#231a10", anchor="mm")
g.arc(box(158, 410, 334, 586), 190, 255, fill="white", width=14 * K)
cover.paste(glass, (0, 0), glass)

draw.rounded_rectangle(box(40, 700, 560, 862), 24 * K, fill="#fdf6e6")
draw.text(box(300, 750), "SCRABBLE", font=font(72), fill="#0b4f4a", anchor="mm")
draw.text(box(300, 823), "DICT", font=font(58), fill="#b8433a", anchor="mm")

cover.resize((600, 900), Image.LANCZOS).save(ROOT / "assets/cover.png", optimize=True)
