"""Write the 3D model of the PC Emulator icon as an OBJ file, built from cubes.

Usage: models.py
"""
import sys
from pathlib import Path

ROOT_DIR = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT_DIR / "sdk" / "tools"))
from objmodel import GREEN, INK, RED, Model, write  # noqa: E402

OUTPUT_DIR = ROOT_DIR / "assets" / "models"


def pc():
    """A desktop computer with a prompt on its screen, on top of its case with two drives"""
    case, dark = 0xe4dcc4, 0xa8a088
    m = Model().round(0, 0, 0, 19, 5, 7, case).box(1, 3, 7, 8, 1, 1, INK).box(1, 1, 7, 8, 1, 1, INK)
    m.box(11, 1, 7, 1, 3, 1, dark).box(13, 1, 7, 1, 3, 1, dark).box(16, 3, 7, 1, 1, 1, GREEN).box(16, 1, 7, 1, 1, 1, RED)
    m.box(6, 5, 1, 7, 1, 4, dark)
    m.round(1, 6, 0, 17, 13, 6, case).box(3, 8, 6, 13, 9, 1, 0x14283c)
    return m.art(["#......", ".#.....", "..#....", ".#.....", "#...###"], {"#": 0x7ef08c}, 5, 10, 7)


if __name__ == "__main__":
    write(OUTPUT_DIR, "pc", pc())
