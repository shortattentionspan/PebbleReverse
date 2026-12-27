#!/usr/bin/env python3
"""Generate the app store icons (80x80 and 144x144) in store/.

They show the 12 and the minute track, like the menu icon, using the same
strokes as the dial (src/dial.c).

Requires Pillow. Run from anywhere: python3 tools/make_store_icons.py
"""
from pathlib import Path

from PIL import Image, ImageDraw

OUT = Path(__file__).resolve().parent.parent / "store"
BOX = 34  # width and height of the icon in dial units
SCALE = 8  # drawn larger, then reduced for smooth edges

# Stroke centers in dial units, relative to the top left of each digit
ONE = [[(0, 5), (5, 0), (5, 17)]]
TWO = [[(0, 3), (0, 0), (16, 0), (16, 8), (0, 8), (0, 16), (17, 16)]]


def icon(size):
    unit = size * SCALE / BOX
    img = Image.new("L", (size * SCALE, size * SCALE), 0)
    draw = ImageDraw.Draw(img)

    def digit(strokes, left, top):
        for stroke in strokes:
            points = [((left + x) * unit, (top + y) * unit) for x, y in stroke]
            draw.line(points, fill=255, width=round(2 * unit))
            for x, y in points[1:-1]:  # round the corners
                draw.ellipse([x - unit, y - unit, x + unit, y + unit], fill=255)

    for center, width in ((BOX / 2 - 9.5, 1), (BOX / 2, 4), (BOX / 2 + 9.5, 1)):
        draw.rectangle([(center - width / 2) * unit, 0, (center + width / 2) * unit, 4 * unit], fill=255)
    digit(ONE, 3.5, 10)
    digit(TWO, 14.5, 10)
    return img.resize((size, size), Image.BOX).convert("RGB")


if __name__ == "__main__":
    OUT.mkdir(exist_ok=True)
    icon(80).save(OUT / "icon_small_80.png", optimize=True)
    icon(144).save(OUT / "icon_large_144.png", optimize=True)
