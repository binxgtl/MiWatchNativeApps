"""Generate original arcade art and the watchface preview at native resolution."""
import sys
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

project = Path(sys.argv[1])
assets = project / "app/lua"
assets.mkdir(parents=True, exist_ok=True)
(project / "images").mkdir(parents=True, exist_ok=True)
font_dir = Path("/usr/share/fonts/truetype/dejavu")


def font(size):
    return ImageFont.truetype(str(font_dir / "DejaVuSans-Bold.ttf"), size)



def centered(draw, point, label, face, fill, stroke=0, border=None):
    left, top, right, bottom = draw.textbbox((0, 0), label, face)
    draw.text((point[0] - (right + left) / 2, point[1] - (bottom + top) / 2),
              label, font=face, fill=fill, stroke_width=stroke, stroke_fill=border)



def dino(image, x, y, size):
    pixels = [
        ".....####.", "....######", "....##.###", "....######",
        "....####..", "...#####..", "#..######.", "#######...",
        ".######...", "..####....", "..##.#....", "..#..##...",
    ]
    draw = ImageDraw.Draw(image)
    for row, line in enumerate(pixels):
        for col, symbol in enumerate(line):
            if symbol == "#":
                dx, dy = x + size * col, y + size * row
                draw.rectangle((dx, dy, dx + size - 1, dy + size - 1), fill="#7fe0b9")



for side, color, outline in (("w", "#f9f4df", "#263342"), ("b", "#243448", "#faf3d9")):
    for piece, code in zip("kqrbnp", range(0x265A, 0x2660)):
        image = Image.new("RGBA", (30, 30))
        centered(ImageDraw.Draw(image), (15, 15), chr(code), font(27), color, 1, outline)
        image.save(assets / f"arc_{side}{piece}.png")

sprite = Image.new("RGBA", (24, 28))
dino(sprite, 2, 2, 2)
sprite.save(assets / "arc_dino.png")
icons = []
for key, color in (("chess", "#30536c"), ("blocks", "#245f58"), ("runner", "#693e57")):
    icon = Image.new("RGBA", (112, 112))
    draw = ImageDraw.Draw(icon)
    draw.rounded_rectangle((3, 3, 108, 108), radius=25, fill=color, outline="#b6d3da", width=2)
    if key == "chess":
        centered(draw, (56, 54), "\u265e", font(66), "#f6ddad")
    elif key == "blocks":
        for x, y, ink in ((28, 49, "#e4a556"), (28, 27, "#e4a556"), (50, 49, "#e4a556"),
                          (72, 49, "#a8e2ca"), (72, 71, "#a8e2ca")):
            draw.rounded_rectangle((x, y, x + 18, y + 18), radius=3, fill=ink)
    else:
        dino(icon, 31, 26, 5)
    icon.save(assets / f"arc_{key}.png")
    icons.append(icon)

preview = Image.new("RGB", (336, 480), "#101522")
draw = ImageDraw.Draw(preview)
for x, icon in zip((38, 132, 226), icons):
    art = icon.resize((72, 72), Image.Resampling.LANCZOS)
    preview.paste(art, (x, 114), art)
centered(draw, (168, 65), "WRIST ARCADE", font(30), "#a0e6d3")
centered(draw, (168, 214), "Chess  /  Mosaic  /  Dino Hop", font(17), "#ebf2f7")
draw.rounded_rectangle((28, 252, 307, 325), radius=15, fill="#235777")
centered(draw, (168, 289), "INSTALL ALL 3", font(24), "#ffffff")
centered(draw, (168, 381), "Smart Band 10 Pro Global", font(17), "#bfd9ff")
centered(draw, (168, 408), "3.201.026", font(16), "#bfd9ff")
preview.save(project / "images/preview.png")
