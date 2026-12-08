"""The orbit screen's tables: python3 tools/orbit.py OUT.inc

The world is a disc of playfield, reflected, so it sits in the middle of
the screen: 20 pixels of 4 clocks a side, the disc lighting the inner ones.
The kernel draws 121 lines of it; then it puts the kit back.

- OrbPF1, OrbPF2: a line's playfield, the left half (PF1 bit 7 is pixel 4,
  bit 0 pixel 11; PF2 bit 0 is pixel 12, bit 7 pixel 19, next the middle).
- OrbLum: a line's brightness, by line plus the drift: bands, light and dark.
- OrbHue: a world's colour by its kind code (kind + 1; 0 a rock), and the
  wild and the edge after (as TxtKind numbers them).
- OrbDrift: whether a kind's bands drift (weather): farms and capitals.

The disc is 80 clocks across and 118 lines tall (the kernel draws 121): m0/orbit's 64 by 100,
judged "looks good", a quarter bigger.
"""
import math
import sys

LINES = 127
HALF = 10                      # pixels a side at the widest
TOP, HEIGHT = 1, 118


def main(path):
    pf1, pf2 = [0] * LINES, [0] * LINES
    for i in range(HEIGHT):
        t = (i + 0.5) / HEIGHT * 2 - 1
        w = int(round(HALF * math.sqrt(max(0.0, 1 - t * t))))
        lit = range(20 - w, 20)                  # the left half's pixels, to the middle
        a = b = 0
        for p in lit:
            if 4 <= p < 12:
                a |= 0x80 >> (p - 4)
            elif p >= 12:
                b |= 1 << (p - 12)
        pf1[TOP + i], pf2[TOP + i] = a, b
    # bands: 9 to 15 lines each, light and dark in turn, as a gas giant's
    bands, y, k = [], 0, 0
    widths = [11, 9, 14, 8, 12, 10, 15, 9, 13, 8, 12, 14]
    lums = [0x0C, 0x08, 0x0A, 0x06, 0x0C, 0x0A, 0x08, 0x0E, 0x06, 0x0A, 0x08, 0x0C]
    while len(bands) < 128:
        bands += [lums[k % len(lums)]] * widths[k % len(widths)]
        k += 1
    lum = bands[:128]
    # kind codes: 0 rock, 1 farm, 2 mine, 3 yard, 4 capital, 5 outpost, 6 free port, 7 wild, 8 edge
    hue = [0x00, 0xC0, 0x20, 0x00, 0x80, 0x40, 0x60, 0xF0, 0x90]
    drift = [0, 1, 0, 0, 1, 0, 0, 0, 0]
    with open(path, "w") as f:
        f.write("; Made by tools/orbit.py. Do not edit.\n")
        for name, vals in (("OrbPF1", pf1), ("OrbPF2", pf2), ("OrbLum", lum), ("OrbHue", hue),
                           ("OrbDrift", drift)):
            if len(vals) >= 100:
                f.write("        ALIGN 128\n")
            f.write(f"{name}\n")
            for i in range(0, len(vals), 16):
                f.write("        .byte " + ",".join(f"${v:02X}" for v in vals[i:i + 16]) + "\n")


if __name__ == "__main__":
    main(sys.argv[1])
