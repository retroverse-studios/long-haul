"""Tables for the jump test ROM: python3 tools/tables.py OUT.inc

- Side0-2, Span0-2: for a ring whose half-width is w playfield pixels (1-20),
  indexed by p = 20 - w, the leftmost lit pixel of the left half. Side is
  that one pixel; Span is every pixel from it to the middle. The playfield is
  reflected, so the right half mirrors the left. The left half's 20 pixels,
  left to right: PF0 bits 4-7, PF1 bits 7-0, PF2 bits 0-7 (Stella
  Programmer's Guide, "Playfield registers serial output").
- Planet0-3: the planet a line at a time, 192 lines, zero but for the disc
  centred on line 96: 8 dots wide drawn single, double and quad size (13, 26
  and 51 lines tall, so it looks round), and none.
- Lum: a brightness a line, brighter at the planet's middle.
- Rainbow: 16 colours the tunnel's lines cycle through; Grey, straight
  after it, 16 greys for the same.
- StarRow: which line of its band (2-6) each of the 48 stars is drawn on,
  never the band's last, so it is off before the next band moves it.
"""
import math
import random
import sys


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


def disc(height):
    rows = []
    for y in range(height):
        t = (y + 0.5) / height * 2 - 1
        w = 8 * math.sqrt(max(0.0, 1 - t * t))
        n = max(1, int(round(w / 2)) * 2) if abs(t) < 0.98 else 2
        n = min(8, n)
        lo = (8 - n) // 2
        rows.append(sum(1 << (7 - b) for b in range(lo, lo + n)))
    return rows


def planet(height):
    out = [0] * 192
    top = 96 - height // 2
    for i, r in enumerate(disc(height)):
        out[top + i] = r
    return out


def table(f, name, vals, per=16):
    f.write(f"{name}\n")
    for i in range(0, len(vals), per):
        f.write("        .byte " + ",".join(f"${v:02X}" for v in vals[i:i + per]) + "\n")


# ------------------------------------------------------------------ perspective
# The grid and the rays: lines from the vanishing point in the middle. A row
# is 2 lines; d is a row's distance from the middle, 1-48. A playfield dot is
# 4 clocks, a clock about 1.6 lines tall, so a ray at 45 degrees moves out
# 2 / (1.6 * 4) = 0.3125 dots a row.
DOTS_45 = 0.3125


def ray_rows(angles, gap):
    """(PF0, PF1, PF2) for each d 0-48: the left half's dots lit by rays at
    these angles from the vertical, joined from row to row, none within gap
    rows of the middle (the vanishing point is a gap, not a blob)."""
    out = []
    for d in range(49):
        lit = set()
        if d > gap:
            for a in angles:
                s = math.tan(math.radians(a)) * DOTS_45
                lo, hi = int(s * (d - 0.5)), int(s * (d + 0.5))
                for px in range(lo, hi + 1):
                    if px < 20:
                        lit.add(19 - px)
        out.append(pf_bits(sorted(lit)))
    return out


def persp(f):
    table(f, "DRow", [48 - y if y < 48 else y - 47 for y in range(96)])
    # how far away a row is, for the grid's lines across: none within 8 rows
    # of the middle, where they would crowd into a band
    table(f, "Depth", [32] * 8 + [min(255, int(256 / d)) for d in range(8, 49)])
    # the rays' streaks: a gentler curve, so they are spaced all the way out
    # and speed up as they go (the spacing grows with the distance)
    table(f, "DepthR", [255] + [int(48 * math.log2(48 / d)) & 0xFF for d in range(1, 49)])
    for name, angles, gap in (("Ray", (8, 24, 40, 56, 70), 1), ("Grid", (30, 55, 72), 2)):
        rows = ray_rows(angles, gap)
        for k in range(3):
            table(f, f"{name}P{k}", [r[k] for r in rows])
    # the rays' streak: a bright head, a tail toward the middle, then dark
    table(f, "GradC", [0x0E, 0x9E, 0x9A, 0x96, 0x92, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0])
    near = [min(14, 2 + d // 4) & 0xE for d in range(49)]
    table(f, "GridPC", [0x50 | (n // 2 + 2) for n in near])
    table(f, "GridBK", [0xA0 | n for n in near])


def main(path):
    with open(path, "w") as f:
        f.write("; Made by tools/tables.py. Do not edit.\n")
        for name, kind in (("Side", "side"), ("Span", "span")):
            cols = [pf_bits([p] if kind == "side" else range(p, 20)) for p in range(20)]
            for k in range(3):
                table(f, f"{name}{k}", [c[k] for c in cols], 20)
        for i, h in enumerate((13, 26, 51)):
            f.write("        ALIGN 256\n")
            table(f, f"Planet{i}", planet(h))
        f.write("        ALIGN 256\n")
        table(f, "Planet3", [0] * 192)
        f.write("        ALIGN 256\n")
        lum = [max(2, min(14, int(14 - abs(y - 96) / 26 * 12))) & 0xE for y in range(192)]
        table(f, "Lum", lum)
        table(f, "Rainbow", [0x46, 0x48, 0x4A, 0x3A, 0x2C, 0x1C, 0xDC, 0xCA,
                             0xBA, 0x9A, 0x8A, 0x7A, 0x6A, 0x58, 0x56, 0x44])
        # straight after the rainbow: the rings in greys, a gradient that runs
        table(f, "Grey", [0x02, 0x04, 0x06, 0x08, 0x0A, 0x0C, 0x0E, 0x0E,
                          0x0E, 0x0C, 0x0A, 0x08, 0x06, 0x04, 0x02, 0x02])
        persp(f)
        r = random.Random(11)
        table(f, "StarRow", [r.randrange(1, 6) for _ in range(48)])   # lines 2-6: never the last


if __name__ == "__main__":
    main(sys.argv[1])
