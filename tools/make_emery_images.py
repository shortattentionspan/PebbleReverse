#!/usr/bin/env python3
"""Generate the Pebble Time 2 (emery, 200x228) status icons in resources/images.

The SDK picks "<name>~emery.png" over "<name>.png" on emery.

Requires Pillow. Run from anywhere: python3 tools/make_emery_images.py
"""
from pathlib import Path

from PIL import Image

IMAGES = Path(__file__).resolve().parent.parent / "resources" / "images"


def icon(path):
    """The icons are drawn in 2x2 blocks, so 1.5x is mostly pixel-exact."""
    src = Image.open(path).convert("L")
    big = src.resize((src.width * 3, src.height * 3), Image.NEAREST)
    img = big.resize((src.width * 3 // 2, src.height * 3 // 2), Image.BOX)
    # Snap to the four greys the display can show
    return img.point(lambda v: round(v / 85) * 85)


def main():
    for path in sorted(IMAGES.glob("*.png")):
        if "~" not in path.stem and ("Battery" in path.stem or "luetooth" in path.stem):
            icon(path).save(IMAGES / f"{path.stem}~emery.png", optimize=True)


if __name__ == "__main__":
    main()
