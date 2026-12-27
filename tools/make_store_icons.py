#!/usr/bin/env python3
"""Generate the app store icons (80x80 and 144x144) in store/.

They show the watchface at 10:10 in a dark blue theme, with the dial
(src/dial.c) rearranged to fit a square.

Requires Pillow. Run from anywhere: python3 tools/make_store_icons.py
"""
import math
from pathlib import Path

from PIL import Image, ImageDraw

OUT = Path(__file__).resolve().parent.parent / "store"
DIAL = 144  # everything below is in units of a 144x144 dial
CENTER = DIAL / 2
SCALE = 8  # drawn larger, then reduced for smooth edges

BLUE = (0, 30, 65)
WHITE = (255, 255, 255)
YELLOW = (255, 170, 0)
GRAY = (170, 170, 170)
RED = (230, 60, 70)

# Stroke centers, relative to the top left of each digit
DIGITS = {
    "0": [[(0, 0), (16, 0), (16, 16), (0, 16), (0, 0), (16, 0)]],
    "1": [[(0, 5), (5, 0), (5, 17)]],
    "2": [[(0, 3), (0, 0), (16, 0), (16, 8), (0, 8), (0, 16), (17, 16)]],
    "3": [[(0, 3), (0, 0), (16, 0), (16, 16), (0, 16), (0, 13)], [(2, 8), (16, 8)]],
    "4": [[(12, 17), (12, 0), (0, 11), (17, 11)]],
    "5": [[(17, 0), (0, 0), (0, 8), (16, 8), (16, 16), (0, 16), (0, 13)]],
    "6": [[(14, 0), (0, 0), (0, 16), (16, 16), (16, 8), (0, 8)]],
    "7": [[(-1, 0), (13, 0), (13, 17)]],
    "8": [[(0, 0), (16, 0), (16, 16), (0, 16), (0, 0), (16, 0)], [(0, 8), (16, 8)]],
    "9": [[(16, 8), (0, 8), (0, 0), (16, 0), (16, 16), (-1, 16)]],
}
NUMERALS = [
    ("1", 56, 8), ("2", 67, 8), ("1", 29, 8), ("2", 8, 36), ("3", 8, 64), ("4", 8, 92), ("5", 26, 120),
    ("6", 64, 120), ("7", 105, 120), ("8", 119, 92), ("9", 119, 64), ("1", 109, 36), ("0", 120, 36),
    ("1", 105, 8), ("1", 115, 8),
]


def icon(size, numeral_width, minor_width, second_width):
    unit = size * SCALE / DIAL
    img = Image.new("RGB", (size * SCALE, size * SCALE), BLUE)
    draw = ImageDraw.Draw(img)

    def turned(angle, points):
        """Points given for a hand at 12 o'clock (y is up), turned clockwise around the center."""
        s, c = math.sin(math.radians(angle)), math.cos(math.radians(angle))
        return [((CENTER + x * c + y * s) * unit, (CENTER + x * s - y * c) * unit) for x, y in points]

    # Minute track: rays from the center, with the inside cleared
    for minute in range(60):
        major = minute % 5 == 0
        half = 2 if major else minor_width / 2
        draw.polygon(turned(minute * 6, [(-half, 30), (-half, 120), (half, 120), (half, 30)]), fill=YELLOW if major else GRAY)
    draw.rectangle([4 * unit, 4 * unit, (DIAL - 4) * unit - 1, (DIAL - 4) * unit - 1], fill=BLUE)

    r = numeral_width * unit / 2
    for digit, left, top in NUMERALS:
        for stroke in DIGITS[digit]:
            points = [((left + x) * unit, (top + y) * unit) for x, y in stroke]
            draw.line(points, fill=WHITE, width=round(2 * r))
            for x, y in points[1:-1]:  # round the corners
                draw.ellipse([x - r, y - r, x + r, y + r], fill=WHITE)

    # Hands, each with an outline. Angles are negative because the dial runs counterclockwise.
    for angle, half, length in ((-305, 4.6, 38), (-60, 3.8, 56)):
        for border, color in ((1.2, BLUE), (0, WHITE)):
            w, tip, shoulder = half + border, 1.6 + border, length - 2 * half
            draw.polygon(turned(angle, [(-w, -10 - border), (w, -10 - border), (w, shoulder), (tip, length + border),
                                        (-tip, length + border), (-w, shoulder)]), fill=color)
    half = second_width / 2
    draw.polygon(turned(-216, [(-half, -12), (half, -12), (half, 58), (-half, 58)]), fill=RED)
    draw.ellipse([(CENTER - 3) * unit, (CENTER - 3) * unit, (CENTER + 3) * unit, (CENTER + 3) * unit], fill=RED)
    return img.resize((size, size), Image.BOX)


if __name__ == "__main__":
    OUT.mkdir(exist_ok=True)
    # Thin lines are a bit heavier on the small icon, to keep them visible
    icon(80, 2.7, 1.4, 2.2).save(OUT / "icon_small_80.png", optimize=True)
    icon(144, 2, 1.1, 1.6).save(OUT / "icon_large_144.png", optimize=True)
