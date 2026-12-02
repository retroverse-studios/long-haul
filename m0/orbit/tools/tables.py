"""Tables for the orbit test ROM: python3 tools/tables.py OUT.inc

The screen is 96 rows of 2 lines. Line B of a row shows a row of text;
line A, between, readies it.

- Col0-5: the text, 12 characters across in 48 dots: byte k of a row is
  characters 2k and 2k+1, a 3-dot glyph and a gap each (the lab kit's font).
  Rows with no text are 0.
- PlP0, PlP1, PlP2: the world, a disc in the playfield's right half (reflected:
  from clock 80, PF2 bits 7-0, then PF1 bits 0-7, then PF0 bits 7-4).
  Its left half is the mirror image, drawn in black.
- PlCol: the world's colour a row: bands, brighter toward its middle.
"""
import importlib.util
import math
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
spec = importlib.util.spec_from_file_location(
    "kitfont", os.path.join(HERE, "..", "..", "..", "kit", "tools", "make_font.py"))
kitfont = importlib.util.module_from_spec(spec)
spec.loader.exec_module(kitfont)
GLYPH = kitfont.G

ROWS = 96
TEXT = [                         # (first row, text), 12 characters at most
    (6, "VEKOR"),
    (13, "CAPITAL"),
    (20, "TECH 7"),
    (32, "GRAIN    38"),
    (39, "ORE      71"),
    (46, "PARTS    55"),
    (58, "PIRATES"),
    (65, "3 DAYS AGO"),
    (77, "> DOCK"),
    (84, "  SCAN LEAVE"),
]
CENTRE_CLOCK = 124              # the world's middle; its left edge must be past clock 88
RADIUS_DOTS = 8                 # playfield dots, 4 clocks each
CENTRE_ROW = 46
BANDS = [0xC0, 0xC0, 0xB0, 0xC0, 0x90, 0x90, 0xC0, 0xD0, 0xC0, 0xB0, 0x90]


def text_cols():
    cols = [[0] * ROWS for _ in range(6)]
    for top, s in TEXT:
        s = s.ljust(12)[:12]
        for r in range(5):
            for k in range(6):
                byte = 0
                for half, ch in enumerate(s[2 * k:2 * k + 2]):
                    row = GLYPH.get(ch.upper(), GLYPH[" "])[r]
                    for b, dot in enumerate(row):
                        if dot == "#":
                            byte |= 1 << (7 - (4 * half + b))
                cols[k][top + r] = byte
    return cols


def planet():
    p0, p1, p2, col = [0] * ROWS, [0] * ROWS, [0] * ROWS, [0] * ROWS
    ry = RADIUS_DOTS * 4 * 1.6 / 2          # in rows of 2 lines
    for row in range(ROWS):
        t = (row - CENTRE_ROW) / ry
        if abs(t) >= 1:
            continue
        half = RADIUS_DOTS * 4 * math.sqrt(1 - t * t)       # clocks
        lo, hi = CENTRE_CLOCK - half, CENTRE_CLOCK + half
        for j in range(20):                                 # right-half dots
            c0 = 80 + 4 * j
            if c0 + 2 >= lo and c0 + 2 <= hi:
                if j < 8:
                    p2[row] |= 1 << (7 - j)
                elif j < 16:
                    p1[row] |= 1 << (j - 8)
                else:
                    p0[row] |= 1 << (7 - (j - 16))
        band = BANDS[int((t + 1) / 2 * len(BANDS)) % len(BANDS)]
        lum = max(2, min(14, int(14 - abs(t) * 10))) & 0xE
        col[row] = band | lum
    assert all(not (v & 0xE0) for v in p2), "the world reaches the middle"
    return p0, p1, p2, col


def table(f, name, vals, per=16):
    f.write(f"{name}\n")
    for i in range(0, len(vals), per):
        f.write("        .byte " + ",".join(f"${v:02X}" for v in vals[i:i + per]) + "\n")


def main(path):
    cols = text_cols()
    p0, p1, p2, col = planet()
    with open(path, "w") as f:
        f.write("; Made by tools/tables.py. Do not edit.\n")
        f.write(f"ROWS = {ROWS}\n")
        # two tables a page, so no read in the kernel crosses one (a cycle
        # more would move the text's timed stores)
        named = [(f"Col{k}", cols[k]) for k in range(6)] + [("PlP0", p0), ("PlP1", p1), ("PlP2", p2), ("PlCol", col)]
        for i, (name, vals) in enumerate(named):
            if i % 2 == 0:
                f.write("        ALIGN 256\n")
            table(f, name, vals)


if __name__ == "__main__":
    main(sys.argv[1])
