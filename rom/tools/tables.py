"""Tables for the quadrant screen: python3 tools/tables.py OUT.inc

The quadrant's picture is 120 lines (15 bands of 8); the seventh line of
each band and the lines under the picture are the kernel's. The tables
are packed one after another: a read that crosses a page costs a cycle, and
the kernel has one to spare before each of its objects.

- Star0-2, Star3: the star a line at a time, a disc 8 dots wide drawn single,
  double or quad size (13, 26, 51 lines tall), centred on line 60; and none.
- Lum: a brightness a line: a gradient across the star, bright elsewhere (the
  background stars share the star's colour register).
- WorldRow: a small disc on lines 100-107, where the worlds are. It starts on
  a band's line 4, so the next band's two set-up lines, which hold the line
  before them, fall on its middle rows, which are the same.
- StRow: the station, on lines 14-17.
- NebL, NebR: the nebula's playfield (PF1, PF2, reflected) for each of the 15
  bands: none, and two shapes.
- StarRow: which line of its band (2-6) each band's background star is on,
  as an offset from the band's line 1 (1-5).

As m0/galaxy's tools/tables.py, which this grows from.
"""
import math
import random
import sys

LINES = 120
BANDS = 15
MID = 60


def pf_bits(pixels):
    """The left half's lit pixels (0-19) -> (PF0, PF1, PF2)."""
    p0 = p1 = p2 = 0
    for p in pixels:
        if p < 4:
            p0 |= 1 << (4 + p)
        elif p < 12:
            p1 |= 1 << (7 - (p - 4))
        else:
            p2 |= 1 << (p - 12)
    return p0, p1, p2


def disc(height, width=8):
    rows = []
    for y in range(height):
        t = (y + 0.5) / height * 2 - 1
        w = width * math.sqrt(max(0.0, 1 - t * t))
        n = min(width, max(2, int(round(w / 2)) * 2))
        lo = (8 - n) // 2
        rows.append(sum(1 << (7 - b) for b in range(lo, lo + n)))
    return rows


def lines_with(rows, top):
    out = [0] * LINES
    for i, r in enumerate(rows):
        out[top + i] = r
    return out


def star(height):
    return lines_with(disc(height), MID - height // 2)


def table(f, name, vals, per=16):
    f.write(f"{name}\n")
    for i in range(0, len(vals), per):
        f.write("        .byte " + ",".join(f"${v:02X}" for v in vals[i:i + per]) + "\n")


def nebula(seed):
    """A thin cloud of dots on a checkerboard, densest in the middle of its
    shape: (PF1, PF2) a band."""
    r = random.Random(seed)
    cx, cy = r.uniform(6, 14), r.uniform(5, 10)
    rx, ry = r.uniform(5, 9), r.uniform(3, 6)
    out = []
    for band in range(BANDS):
        lit = []
        for p in range(4, 20):
            d = ((p - cx) / rx) ** 2 + ((band - cy) / ry) ** 2
            if d < 1 and (p + band) % 2 == 0 and r.random() < 0.85 - 0.6 * d:
                lit.append(p)
        _, p1, p2 = pf_bits(lit)
        out.append((p1, p2))
    return out


def main(path):
    lum = [0x0C] * LINES
    for y in range(MID - 26, MID + 26):
        lum[y] = max(2, min(14, int(14 - abs(y - MID) / 26 * 12))) & 0xE
    world = disc(8, 6)
    assert world[3] == world[4] == world[5]     # the rows the set-up lines hold
    rows = random.Random(11)
    big = [("Star0", star(13)), ("Star1", star(26)), ("Star2", star(51)), ("Star3", [0] * LINES),
           ("Lum", lum), ("WorldRow", lines_with(world, 100)),
           ("StRow", lines_with([2, 2, 2, 2], 14))]
    shapes = [[(0, 0)] * BANDS, nebula(3), nebula(8)]
    small = [("StarRow", [rows.randrange(1, 6) for _ in range(BANDS)]),
             ("NebL", [p1 for s in shapes for p1, _ in s]),
             ("NebR", [p2 for s in shapes for _, p2 in s])]
    with open(path, "w") as f:
        f.write("; Made by tools/tables.py. Do not edit.\n")
        f.write(f"Q_LINES = {LINES}\nQ_BANDS = {BANDS}\n")
        for name, vals in big + small:
            table(f, name, vals)


if __name__ == "__main__":
    main(sys.argv[1])
