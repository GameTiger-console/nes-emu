"""Write the 3D model of the NES icon as an OBJ file, built from cubes.

Usage: models.py
"""
import sys
from pathlib import Path

ROOT_DIR = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT_DIR / "sdk" / "tools"))
from objmodel import CREAM, RED, Model, write  # noqa: E402

OUTPUT_DIR = ROOT_DIR / "assets" / "models"


def nes():
    m = Model().round(4, 5, 0, 12, 13, 3, 0x9a9cb0).box(6, 8, 3, 8, 9, 1, RED).box(7, 14, 4, 6, 1, 1, CREAM)
    m.box(7, 12, 4, 4, 1, 1, CREAM)
    m.round(0, 0, 5, 19, 9, 3, 0xdcdce4).box(1, 1, 8, 17, 6, 1, 0x2e3048)
    m.box(3, 2, 9, 1, 3, 1, CREAM).box(2, 3, 9, 3, 1, 1, CREAM)
    m.box(7, 3, 9, 1, 1, 1, 0x9a9cb0).box(9, 3, 9, 1, 1, 1, 0x9a9cb0)
    return m.box(11, 2, 9, 2, 2, 1, RED).box(14, 2, 9, 2, 2, 1, RED)


if __name__ == "__main__":
    write(OUTPUT_DIR, "nes", nes())
