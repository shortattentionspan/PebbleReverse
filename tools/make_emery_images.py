#!/usr/bin/env python3
"""Generate the Pebble Time 2 (emery, 200x228) status icons in resources/images,
and the "lost Bluetooth" icon for all watches.

The SDK picks "<name>~emery.png" over "<name>.png" on emery.

Requires Pillow. Run from anywhere: python3 tools/make_emery_images.py
"""
from pathlib import Path

from PIL import Image, ImageDraw

IMAGES = Path(__file__).resolve().parent.parent / "resources" / "images"
LOST_BLUETOOTH = "Icon Bluetooth disconnected"


def icon(path):
    """The icons are drawn in 2x2 blocks, so 1.5x is mostly pixel-exact."""
    src = Image.open(path).convert("L")
    big = src.resize((src.width * 3, src.height * 3), Image.NEAREST)
    img = big.resize((src.width * 3 // 2, src.height * 3 // 2), Image.BOX)
    # Snap to the four greys the display can show
    return img.point(lambda v: round(v / 85) * 85)


def lost_bluetooth_icon(size, levels):
    """Material Design's "bluetooth_disabled", by Google (Apache License 2.0)."""
    # Outlines from the original 24x24 icon. The last one is a hole.
    shapes = [
        [(13, 5.83), (14.88, 7.71), (13.28, 9.31), (14.69, 10.72), (17.71, 7.7), (12, 2), (11, 2), (11, 7.03), (13, 9.03)],
        [(5.41, 4), (4, 5.41), (10.59, 12), (5, 17.59), (6.41, 19), (11, 14.41), (11, 22), (12, 22), (16.29, 17.71),
         (18.59, 20), (20, 18.59)],
        [(13, 18.17), (13, 14.41), (14.88, 16.29)],
    ]
    scale = 16
    img = Image.new("L", (size * scale, size * scale), 255)
    draw = ImageDraw.Draw(img)
    for i, shape in enumerate(shapes):
        draw.polygon([(x * size * scale / 24, y * size * scale / 24) for x, y in shape], fill=255 if i == 2 else 0)
    step = 255 / (levels - 1)
    return img.resize((size, size), Image.BOX).point(lambda v: round(round(v / step) * step))


def main():
    # Plain black and white at the original size, smoothed on emery
    lost_bluetooth_icon(24, 2).save(IMAGES / f"{LOST_BLUETOOTH}.png", optimize=True)
    for path in sorted(IMAGES.glob("*.png")):
        if "~" not in path.stem and ("Battery" in path.stem or "luetooth" in path.stem):
            icon(path).save(IMAGES / f"{path.stem}~emery.png", optimize=True)
    lost_bluetooth_icon(36, 4).save(IMAGES / f"{LOST_BLUETOOTH}~emery.png", optimize=True)


if __name__ == "__main__":
    main()
