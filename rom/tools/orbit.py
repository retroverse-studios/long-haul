"""The orbit screen's tables: python3 tools/orbit.py OUT.inc

The world is a disc of playfield, reflected, so it sits in the middle of
the screen: 20 pixels of 4 clocks a side, the disc lighting the inner ones.
The kernel draws 121 lines of it; then it puts the kit back.

- OrbPF1, OrbPF2: a line's playfield, the left half (PF1 bit 7 is pixel 4,
  bit 0 pixel 11; PF2 bit 0 is pixel 12, bit 7 pixel 19, next the middle).
- OrbLum: a line's brightness, by line plus the drift: bands, light and dark.
- OrbHue: a world's colour by its kind code (kind + 1; 0 a rock), and the
  wild and the edge after (as TxtKind numbers them).
- OrbMotion: a world's orbit animation by kind code: 0 still, 1 bands drift,
  2 pulsing light (cities/beacons), 3 moon.
- OrbWrittenMotion: hand-chosen motion for each of the 24 written worlds
  (SPEC.md, "Settled (2026-12-06)").
- OrbSpr: 6-line P0 sprites (0..5 moon, 6..11 city/beacon light).
- OrbPulseLum: 16-step luminance curve for the pulsing light (0 = off).
- OrbMoonX: 64-step horizontal orbit positions (0..31 front, 32..63 back).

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
    # motion: 0 still, 1 drift (farms), 2 pulsing light (yards/capitals), 3 moon (outposts/free ports)
    motion = [0, 1, 0, 2, 2, 3, 3, 0, 0]
    # 24 written worlds in model.galaxy.WRITTEN order (SPEC.md, "Settled (2026-12-06)")
    written_motion = [
        2,  # 0  H-9  TOLLGATE (capital)
        2,  # 1  J-7  MERIDIAN (capital)
        2,  # 2  F-6  HALCYON YARD (yard)
        1,  # 3  K-11 BRIGHTWATER (farm)
        3,  # 4  E-10 KESTREL STATION (outpost)
        0,  # 5  I-4  NINEFOLD (mine)
        3,  # 6  D-13 SALTMARCH (free port)
        2,  # 7  B-3  LOW HARBOUR (Drift yard)
        0,  # 8  C-8  THE CHANDLERY (wild)
        2,  # 9  L-6  LANTERN REACH (wild: dark beacon pulses)
        0,  # 10 G-14 COLDWELL (wild)
        0,  # 11 N-12 SHALE (wild)
        1,  # 12 B-15 THE ORCHARD (wild: farm gone wild)
        0,  # 13 O-8  PILGRIM'S REST (wild)
        0,  # 14 E-2  MARROW (wild: still per spec)
        0,  # 15 J-14 GLASSHOUSE (wild)
        2,  # 16 P-15 TINDER (wild: raiders' nest)
        0,  # 17 K-2  HOLLOW (wild: still per spec)
        2,  # 18 A-11 CINDER (wild: dark beacon)
        3,  # 19 H-1  DROVER'S CROSS (wild)
        0,  # 20 L-3  THRESHOLD (edge)
        2,  # 21 N-6  LAST LIGHT (edge: distress pulse)
        2,  # 22 O-3  QUIET (edge: transmitting buoy)
        0,  # 23 P-5  THE LEE (edge)
    ]
    # 6-line P0 sprites: 0..5 round moon, 6..11 city/beacon cluster
    spr = [
        0x30, 0x78, 0xFC, 0xFC, 0x78, 0x30,
        0x20, 0x00, 0x48, 0x10, 0x00, 0x20,
    ]
    # pulsing light luminance (warm amber $1x; 0 = dark/off between pulses)
    pulse_lum = [0x00, 0x00, 0x14, 0x16, 0x18, 0x1A, 0x1C, 0x1E,
                 0x1E, 0x1C, 0x1A, 0x18, 0x16, 0x14, 0x00, 0x00]
    # 64-step circular orbit X (clocks 22..132): 0..31 front (L->R), 32..63 back (R->L)
    moon_x = [int(round(77 - 55 * math.cos(2 * math.pi * i / 64))) for i in range(64)]
    with open(path, "w") as f:
        f.write("; Made by tools/orbit.py. Do not edit.\n")
        for name, vals, align in (
            ("OrbPF1", pf1, 128),
            ("OrbPF2", pf2, 128),
            ("OrbLum", lum, 128),
            ("OrbSpr", spr, 16),
            ("OrbMoonX", moon_x, 64),
            ("OrbHue", hue, 0),
            ("OrbMotion", motion, 0),
            ("OrbWrittenMotion", written_motion, 0),
            ("OrbPulseLum", pulse_lum, 0),
        ):
            if align:
                f.write(f"        ALIGN {align}\n")
            f.write(f"{name}\n")
            for i in range(0, len(vals), 16):
                f.write("        .byte " + ",".join(f"${v:02X}" for v in vals[i:i + 16]) + "\n")


if __name__ == "__main__":
    main(sys.argv[1])
