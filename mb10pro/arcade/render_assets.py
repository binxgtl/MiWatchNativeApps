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



def runner(frame):
    image = Image.new("RGBA", (31, 32))
    draw = ImageDraw.Draw(image)
    body = [
        (0, 14), (4, 18), (9, 18), (11, 15), (14, 14), (15, 10),
        (18, 9), (16, 5), (20, 6), (20, 3), (23, 8), (27, 8),
        (30, 12), (30, 15), (25, 17), (21, 17), (21, 21), (19, 25),
        (13, 26), (9, 24), (5, 22), (2, 19),
    ]
    draw.polygon(body, fill="#dfdfdc")
    draw.rectangle((25, 10, 26, 11), fill="#202428")
    draw.line((11, 16, 10, 20), fill="#83898b")
    draw.line((14, 15, 13, 20), fill="#83898b")
    feet = (
        ((13, 24, 12, 30), (18, 24, 20, 28)),
        ((13, 24, 16, 28), (18, 24, 17, 30)),
        ((13, 24, 10, 27), (18, 24, 20, 26)),
    )
    for x, y, toe_x, toe_y in feet[frame]:
        draw.line((x, y, toe_x, toe_y, toe_x + 3, toe_y), fill="#dfdfdc", width=2)
    return image


def saltflat():
    image = Image.new("RGB", (304, 206), "#181c22")
    draw = ImageDraw.Draw(image)
    draw.rectangle((0, 0, 303, 205), outline="#292e34")
    draw.ellipse((236, 33, 255, 52), outline="#50565c")
    hill = [(1, 151), (36, 130), (49, 130), (64, 116), (91, 116),
            (107, 134), (145, 149), (171, 142), (201, 116), (227, 116),
            (258, 140), (274, 140), (302, 151)]
    draw.polygon(hill + [(302, 161), (1, 161)], fill="#20252b")
    draw.line(hill, fill="#33393f")
    draw.line((1, 162, 302, 162), fill="#bdbeb9")
    for x, y, width in ((5, 170, 24), (44, 178, 8), (83, 168, 17),
                        (128, 182, 30), (176, 172, 13), (205, 185, 7), (239, 169, 22),
                        (281, 179, 14)):
        draw.line((x, y, x + width, y), fill="#3c4146")
    return image


for side, color, outline in (("w", "#f9f4df", "#263342"), ("b", "#243448", "#faf3d9")):
    for piece, code in zip("kqrbnp", range(0x265A, 0x2660)):
        image = Image.new("RGBA", (30, 30))
        centered(ImageDraw.Draw(image), (15, 15), chr(code), font(27), color, 1, outline)
        image.save(assets / f"arc_{side}{piece}.png")

for index, pose in enumerate(("stride0", "stride1", "takeoff")):
    runner(index).save(assets / f"arc_{pose}.png")
for index, height in enumerate((22, 30)):
    rock = Image.new("RGBA", (16, height))
    ImageDraw.Draw(rock).polygon(
        [(0, height - 1), (2, 7), (6, 0), (10, 4), (13, 12), (15, height - 1)],
        fill="#aaaead", outline="#c6c8c4",
    )
    rock.save(assets / f"arc_rock{index}.png")
saltflat().save(assets / "arc_saltflat.png")
icons = []
for key, color in (("chess", "#30536c"), ("blocks", "#245f58"), ("runner", "#2b3138")):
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
        art = runner(0).resize((62, 64), Image.Resampling.NEAREST)
        icon.alpha_composite(art, (25, 23))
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
