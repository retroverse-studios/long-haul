"""Three 96x48 illustrated card scenes (1-bit monochrome) + animated lights,
emitted into build/gen/card_pic.inc for SL_CPICS:

    python3 tools/card_pic.py build/gen/card_pic.inc

  0. CardPicRaid — Two raider gunships banking through space + targeting reticle.
  1. CardPicBar  — Cantina table, silhouettes, glasses, lamp + blinking neon.
  2. CardPicOrry — ORRY optical aperture & telemetry grid + pulsing sensor eye.

Each picture is 12 columns of 48 bytes (576 B), stored bottom-up (row 47..0)
for RAM_PIC indices 32..79 (rows 48..79 hold 4 lines of 24-column card text).
"""
import sys

W, H = 96, 48


def canvas():
    lit = set()

    def dot(x, y):
        if 0 <= x < W and 0 <= y < H:
            lit.add((x, y))

    def clear(x, y):
        lit.discard((x, y))

    def rect(x0, y0, x1, y1):
        for y in range(y0, y1 + 1):
            for x in range(x0, x1 + 1):
                dot(x, y)

    def clear_rect(x0, y0, x1, y1):
        for y in range(y0, y1 + 1):
            for x in range(x0, x1 + 1):
                clear(x, y)

    def hline(x0, x1, y):
        rect(x0, y, x1, y)

    def vline(x, y0, y1):
        rect(x, y0, x, y1)

    def box(x0, y0, x1, y1):
        hline(x0, x1, y0)
        hline(x0, x1, y1)
        vline(x0, y0, y1)
        vline(x1, y0, y1)

    return lit, dot, clear, rect, clear_rect, hline, vline, box


def pic_raid():
    """CPIC_RAID (0): Raider gunships banking across stars + cockpit HUD brackets."""
    lit, dot, clear, rect, clear_rect, hline, vline, box = canvas()
    # Frame border
    box(0, 0, 95, 47)
    # Starfield
    for x, y in ((8, 6), (17, 11), (26, 4), (44, 7), (61, 5), (78, 9), (87, 15),
                 (12, 34), (29, 40), (54, 38), (74, 41), (86, 33)):
        dot(x, y)
    # Cockpit HUD targeting brackets in centre
    hline(33, 39, 10)
    vline(33, 10, 16)
    hline(56, 62, 10)
    vline(62, 10, 16)
    hline(33, 39, 36)
    vline(33, 30, 36)
    hline(56, 62, 36)
    vline(62, 30, 36)
    # Lead raider gunship (centre): swept delta wings + twin engine pods
    for dy, w in enumerate((1, 2, 3, 5, 7, 10, 13, 15, 11, 6, 3)):
        y = 17 + dy
        hline(48 - w, 48 + w, y)
    # Cockpit slit dark
    hline(46, 50, 20)
    clear_rect(46, 20, 50, 21)
    # Wingman raider on upper-left
    for dy, w in enumerate((1, 2, 4, 6, 8, 5, 2)):
        hline(20 - w, 20 + w, 17 + dy)
    clear(20, 19)
    # Wingman raider on upper-right
    for dy, w in enumerate((1, 2, 4, 6, 8, 5, 2)):
        hline(75 - w, 75 + w, 15 + dy)
    clear(75, 17)
    # Bottom HUD bar
    hline(4, 91, 43)
    for x in range(8, 90, 10):
        vline(x, 42, 44)
    # Blinking lock-on light at centre reticle: col 6 (x=48..55), rows 12..14, bits $C0
    return lit, (6, 12, 0xC0, 3)


def pic_bar():
    """CPIC_BAR (1): Bar booth confrontation / dealer across a table + blinking neon."""
    lit, dot, clear, rect, clear_rect, hline, vline, box = canvas()
    box(0, 0, 95, 47)
    # Back window with stars
    box(6, 5, 44, 22)
    for x, y in ((11, 9), (18, 15), (27, 8), (35, 13), (40, 18), (14, 19)):
        dot(x, y)
    # Hanging lamp over table
    vline(48, 1, 9)
    hline(43, 53, 10)
    hline(41, 55, 11)
    # Neon sign frame on upper right: animated bars col 9 (x=72..79), rows 7..10, bits $7E
    box(69, 5, 89, 13)
    # Patron silhouette sitting on left side of booth
    rect(21, 18, 29, 25)      # head
    clear_rect(25, 20, 28, 21)
    rect(16, 26, 33, 37)      # shoulders/coat
    # Second figure / dealer silhouette on right side
    rect(66, 17, 74, 24)      # head + brimmed collar
    hline(64, 76, 18)
    clear_rect(67, 20, 70, 21)
    rect(61, 25, 79, 37)      # coat
    # Table in centre foreground
    clear_rect(12, 36, 83, 46)
    hline(12, 83, 36)
    hline(12, 83, 38)
    vline(24, 39, 46)
    vline(71, 39, 46)
    # Glasses & data-chip / dice on table
    rect(37, 33, 39, 35)
    rect(56, 33, 58, 35)
    hline(45, 50, 34)
    return lit, (9, 7, 0x7E, 4)


def pic_orry():
    """CPIC_ORRY (2): ORRY optical aperture & telemetry waves + pulsing pupil."""
    lit, dot, clear, rect, clear_rect, hline, vline, box = canvas()
    box(0, 0, 95, 47)
    # Side telemetry bars (left and right panels)
    box(4, 5, 25, 42)
    box(70, 5, 91, 42)
    for y in range(9, 40, 5):
        w = 6 + ((y * 7) % 12)
        hline(7, 7 + w, y)
        hline(88 - w, 88, y)
    # Central circular aperture housing for ORRY
    cx, cy = 48, 23
    for y in range(4, 43):
        for x in range(29, 68):
            d2 = (x - cx) ** 2 + (y - cy) ** 2
            if 225 <= d2 <= 324 or 64 <= d2 <= 90:
                dot(x, y)
    # Crosshair ticks around outer ring
    hline(27, 32, cy)
    hline(64, 69, cy)
    vline(cx, 3, 7)
    vline(cx, 39, 43)
    # Pulsing central pupil: col 5 (x=40..47) + col 6 -> put clean 4x4 pupil in col 6 (x=48..55), rows 21..24, bits $F0
    return lit, (6, 21, 0xF0, 4)


def columns(lit):
    cols = []
    for c in range(12):
        col = []
        for y in range(H - 1, -1, -1):
            v = 0
            for b in range(8):
                if (c * 8 + b, y) in lit:
                    v |= 0x80 >> b
            col.append(v)
        cols.append(col)
    return cols


def main(path):
    pics = [
        ("CL0", "CardPicRaid", *pic_raid()),
        ("CL1", "CardPicBar", *pic_bar()),
        ("CL2", "CardPicOrry", *pic_orry()),
    ]
    with open(path, "w") as f:
        f.write("; Made by tools/card_pic.py. Do not edit.\n")
        for prefix, label, lit, (lc, lt, lb, lr) in pics:
            f.write(f"{prefix}_COL = {lc}\n{prefix}_TOP = {lt}\n{prefix}_BITS = ${lb:02X}\n{prefix}_ROWS = {lr}\n")
        for prefix, label, lit, _ in pics:
            f.write(f"{label}\n")
            for col in columns(lit):
                for i in range(0, 48, 16):
                    f.write("        .byte " + ",".join(f"${v:02X}" for v in col[i:i + 16]) + "\n")


if __name__ == "__main__":
    main(*sys.argv[1:])
