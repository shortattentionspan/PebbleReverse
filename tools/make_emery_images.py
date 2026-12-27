#!/usr/bin/env python3
"""Generate the Pebble Time 2 (emery, 200x228) artwork in resources/images.

The dial is redrawn at native resolution rather than stretched, so strokes stay
sharp. The SDK picks "<name>~emery.png" over "<name>.png" on emery.

Requires Pillow. Run from anywhere: python3 tools/make_emery_images.py
"""
import math
from pathlib import Path

from PIL import Image, ImageDraw

IMAGES = Path(__file__).resolve().parent.parent / "resources" / "images"
OLD_W, OLD_H = 144, 168
W, H = 200, 228
SX, SY = W / OLD_W, H / OLD_H
SS = 8  # supersampling factor for antialiasing

STROKE = 3       # numeral stroke (2px on the original dial)
BAND = 5.5       # depth of the minute track (4px originally)
HOUR_TICK = 6    # 4px originally
MINUTE_TICK = 1.5  # 1px originally

# Numerals as stroke centrelines in a 22x22 box.
GLYPHS = {
    "0": [[(0, 0), (22, 0), (22, 22), (0, 22), (0, 0)]],
    "1": [[(0, 7), (7, 0), (7, 23.5)]],
    "2": [[(0, 4), (0, 0), (22, 0), (22, 11), (0, 11), (0, 22), (23.5, 22)]],
    "3": [[(0, 4), (0, 0), (22, 0), (22, 22), (0, 22), (0, 18)], [(3, 11), (22, 11)]],
    "4": [[(17, 23.5), (17, 0), (0, 15), (23.5, 15)]],
    "5": [[(23.5, 0), (0, 0), (0, 11), (22, 11), (22, 22), (0, 22), (0, 18)]],
    "6": [[(20, 0), (0, 0), (0, 22), (22, 22), (22, 11), (0, 11)]],
    "7": [[(-1.5, 0), (18, 0), (18, 23.5)]],
    "8": [[(0, 0), (22, 0), (22, 22), (0, 22), (0, 0)], [(0, 11), (22, 11)]],
    "9": [[(22, 11), (0, 11), (0, 0), (22, 0), (22, 22), (-1.5, 22)]],
}

# (digit, x, y): top-left stroke centre of each digit on the original dial.
NUMERALS = [
    ("1", 29, 8),
    ("1", 56, 8), ("2", 67, 8),
    ("1", 105, 8), ("1", 115, 8),
    ("2", 8, 43), ("1", 109, 43), ("0", 120, 43),
    ("3", 8, 76), ("9", 119, 76),
    ("4", 8, 110), ("8", 119, 110),
    ("5", 26, 144), ("6", 64, 144), ("7", 105, 144),
]

# "pebble" wordmark: hairlines on an 8x8 x-height, one glyph every 10px.
BADGE_ADVANCE = 10
BADGE = [
    ("p", 0), ("e", 1), ("b", 2), ("b", 3), ("l", 4), ("e", 4.4),
]
BADGE_GLYPHS = {
    "p": [[(0, 11), (0, 0), (7, 0), (7, 7), (0, 7)]],
    "e": [[(7, 7), (0, 7), (0, 0), (7, 0), (7, 4), (0, 4)]],
    "b": [[(0, -3), (0, 7), (7, 7), (7, 0), (0, 0)]],
    "l": [[(0, -3), (0, 7), (1, 7)]],
}


def ticks(draw):
    """60 radial marks, clipped to a band around the edge of the screen."""
    for minute in range(60):
        a = math.radians(minute * 6)
        dx, dy = math.sin(a), -math.cos(a)
        # Distance along the ray at which it leaves the screen, plus overshoot.
        r = min(W / 2 / abs(dx) if abs(dx) > 1e-9 else 1e9,
                H / 2 / abs(dy) if abs(dy) > 1e-9 else 1e9) + 20
        half = (HOUR_TICK if minute % 5 == 0 else MINUTE_TICK) / 2
        cx, cy = W / 2, H / 2
        nx, ny = -dy * half, dx * half
        draw.polygon([((cx + s * nx + d * dx) * SS, (cy + s * ny + d * dy) * SS)
                      for s, d in ((1, 0), (1, r), (-1, r), (-1, 0))], fill=0)
    draw.rectangle([BAND * SS, BAND * SS, (W - BAND) * SS - 1, (H - BAND) * SS - 1], fill=255)


def stroke(draw, points, ox, oy, width):
    pts = [((ox + x) * SS, (oy + y) * SS) for x, y in points]
    draw.line(pts, fill=0, width=round(width * SS))
    r = width * SS / 2
    for x, y in pts[1:-1]:  # round the joints
        draw.ellipse([x - r, y - r, x + r - 1, y + r - 1], fill=0)


def finish(img, size):
    """Downsample and snap to the four greys the display can show."""
    img = img.resize(size, Image.BOX)
    return img.point(lambda v: round(v / 85) * 85)


def dial():
    img = Image.new("L", (W * SS, H * SS), 255)
    draw = ImageDraw.Draw(img)
    ticks(draw)
    for digit, x, y in NUMERALS:
        # Centre odd-width strokes on a pixel so straight edges are crisp.
        ox, oy = math.floor(x * SX) + 0.5, math.floor(y * SY) + 0.5
        for line in GLYPHS[digit]:
            stroke(draw, line, ox, oy, STROKE)
    left = (W - (BADGE[-1][1] * BADGE_ADVANCE + 8)) // 2 + 0.5
    top = math.floor(47 * SY) + 0.5
    for char, slot in BADGE:
        for line in BADGE_GLYPHS[char]:
            pts = [(left + slot * BADGE_ADVANCE + x, top + y) for x, y in line]
            for (x0, y0), (x1, y1) in zip(pts, pts[1:]):
                draw.rectangle([(min(x0, x1) - .5) * SS, (min(y0, y1) - .5) * SS,
                                (max(x0, x1) + .5) * SS - 1, (max(y0, y1) + .5) * SS - 1], fill=0)
    return finish(img, (W, H))


def date_window():
    w, h = 38, 28
    img = Image.new("L", (w, h), 0)
    ImageDraw.Draw(img).rectangle([1, 1, w - 2, h - 2], outline=255)
    return img


def icon(path):
    """Status icons are drawn in 2x2 blocks, so 1.5x is mostly pixel-exact."""
    src = Image.open(path).convert("L")
    big = src.resize((src.width * 3, src.height * 3), Image.NEAREST)
    return finish(big, (src.width * 3 // 2, src.height * 3 // 2))


def save(img, name):
    img.save(IMAGES / f"{name}~emery.png", optimize=True)


def main():
    save(dial(), "modern_background_new")
    save(date_window(), "Black Date Window")
    for path in sorted(IMAGES.glob("*.png")):
        if "~" not in path.stem and ("Battery" in path.stem or "luetooth" in path.stem):
            save(icon(path), path.stem)


if __name__ == "__main__":
    main()
