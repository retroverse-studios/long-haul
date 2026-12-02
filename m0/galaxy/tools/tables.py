"""Tables for the galaxy test ROM: python3 tools/tables.py OUT.inc

The quadrant's picture is 152 lines (19 bands of 8); the tables a line long
each sit in a page of their own, so reading them never crosses a page and
costs a cycle more. The small tables fill the rest of those pages.

- Star0-2, Star3: the star a line at a time, a disc 8 dots wide drawn
  single, double or quad size (13, 26, 51 lines tall); and none.
- Lum: a brightness a line: a gradient across the star, bright elsewhere (the
  background stars share the star's colour register).
- WorldRow: a small disc on lines 116-123, where the worlds are.
- StRow: the station, on lines 18-21 (2 turns the ball on).
- Side0-2, Span0-2, Grey: the grey rings (as the jump ROM).
- NebL, NebR: the nebula's playfield (PF1, PF2, reflected) for each of the 19
  bands: none, and two shapes.
- Font: the HUD's 3 by 5 letters, a row at a time, each a nibble with the
  dots in bits 3-1 left to right and bit 0 the gap. Rev4 turns a nibble round
  for PF2, whose dots run the other way.
- StarRow: which line of its band (2-6) each band's star is on.
"""
import math
import random
import sys

LINES = 152

GLYPHS = {
    "0": ["###", "#.#", "#.#", "#.#", "###"], "1": [".#.", "##.", ".#.", ".#.", "###"],
    "2": ["###", "..#", "###", "#..", "###"], "3": ["###", "..#", ".##", "..#", "###"],
    "4": ["#.#", "#.#", "###", "..#", "..#"], "5": ["###", "#..", "###", "..#", "###"],
    "6": ["###", "#..", "###", "#.#", "###"], "7": ["###", "..#", "..#", ".#.", ".#."],
    "8": ["###", "#.#", "###", "#.#", "###"], "9": ["###", "#.#", "###", "..#", "###"],
    "A": [".#.", "#.#", "###", "#.#", "#.#"], "B": ["##.", "#.#", "##.", "#.#", "##."],
    "C": [".##", "#..", "#..", "#..", ".##"], "D": ["##.", "#.#", "#.#", "#.#", "##."],
    "E": ["###", "#..", "##.", "#..", "###"], "F": ["###", "#..", "##.", "#..", "#.."],
    "G": [".##", "#..", "#.#", "#.#", ".##"], "H": ["#.#", "#.#", "###", "#.#", "#.#"],
    "I": ["###", ".#.", ".#.", ".#.", "###"], "J": ["..#", "..#", "..#", "#.#", ".#."],
    "K": ["#.#", "#.#", "##.", "#.#", "#.#"], "L": ["#..", "#..", "#..", "#..", "###"],
    "M": ["#.#", "###", "###", "#.#", "#.#"], "N": ["##.", "#.#", "#.#", "#.#", "#.#"],
    "O": [".#.", "#.#", "#.#", "#.#", ".#."], "P": ["##.", "#.#", "##.", "#..", "#.."],
    "-": ["...", "...", "###", "...", "..."], " ": ["...", "...", "...", "...", "..."],
    ">": ["#..", ".#.", "..#", ".#.", "#.."],
}
ORDER = "0123456789ABCDEFGHIJKLMNOP- >"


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
    return lines_with(disc(height), 76 - height // 2)


def table(f, name, vals, per=16):
    f.write(f"{name}\n")
    for i in range(0, len(vals), per):
        f.write("        .byte " + ",".join(f"${v:02X}" for v in vals[i:i + per]) + "\n")


def nebula(seed):
    """A thin cloud of dots on a checkerboard, densest in the middle of its
    shape: (PF1, PF2) a band."""
    r = random.Random(seed)
    cx, cy = r.uniform(6, 14), r.uniform(6, 12)
    rx, ry = r.uniform(5, 9), r.uniform(4, 7)
    out = []
    for band in range(19):
        lit = []
        for p in range(4, 20):
            d = ((p - cx) / rx) ** 2 + ((band - cy) / ry) ** 2
            if d < 1 and (p + band) % 2 == 0 and r.random() < 0.85 - 0.6 * d:
                lit.append(p)
        _, p1, p2 = pf_bits(lit)
        out.append((p1, p2))
    return out


def main(path):
    small = []                       # (name, values), to fill the pages' tails
    small.append(("StarRow", [random.Random(11).randrange(1, 6) for _ in range(19)]))
    for name, kind in (("Side", "side"), ("Span", "span")):
        cols = [pf_bits([p] if kind == "side" else range(p, 20)) for p in range(20)]
        for k in range(3):
            small.append((f"{name}{k}", [c[k] for c in cols]))
    small.append(("Grey", [0x02, 0x04, 0x06, 0x08, 0x0A, 0x0C, 0x0E, 0x0E,
                           0x0E, 0x0C, 0x0A, 0x08, 0x06, 0x04, 0x02, 0x02]))
    shapes = [[(0, 0)] * 19, nebula(3), nebula(8)]
    small.append(("NebL", [p1 for s in shapes for p1, _ in s]))
    small.append(("NebR", [p2 for s in shapes for _, p2 in s]))
    for r in range(5):
        small.append((f"Font{r}", [int(GLYPHS[c][r].replace("#", "1").replace(".", "0") + "0", 2)
                                   for c in ORDER]))
    small.append(("Rev4", [int(f"{n:04b}"[::-1], 2) for n in range(16)]))

    lum = [0x0C] * LINES
    for y in range(76 - 26, 76 + 26):
        lum[y] = max(2, min(14, int(14 - abs(y - 76) / 26 * 12))) & 0xE
    big = [("Star0", star(13)), ("Star1", star(26)), ("Star2", star(51)), ("Star3", [0] * LINES),
           ("Lum", lum), ("WorldRow", lines_with(disc(8, 6), 116)),
           ("StRow", lines_with([2, 2, 2, 2], 18))]
    with open(path, "w") as f:
        f.write("; Made by tools/tables.py. Do not edit.\n")
        for i, c in enumerate(ORDER):
            name = {"-": "G_DASH", " ": "G_SPACE", ">": "G_ARROW"}.get(c, f"G_{c}")
            f.write(f"{name} = {i}\n")
        f.write(f"N_GLYPHS = {len(ORDER)}\n")
        for name, vals in big:
            f.write("        ALIGN 256\n")
            table(f, name, vals)
            room = 256 - LINES
            while small and len(small[0][1]) <= room:
                n, v = small.pop(0)
                table(f, n, v)
                room -= len(v)
        assert not small, f"tables left over: {[n for n, _ in small]}"


if __name__ == "__main__":
    main(sys.argv[1])
