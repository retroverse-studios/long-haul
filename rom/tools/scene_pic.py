"""Five 96x48 illustrated M6 cut scenes (1-bit monochrome) + animated lights,
emitted into two 2K slices:

    python3 tools/scene_pic.py build/gen/scene_pic1.inc build/gen/scene_pic2.inc

  Slice SL_SPICS1 (scene_pic1.inc):
    0. ScPicWreck  — Derelict follower ship in debris (Marrow, Last Light) + blinking distress light.
    1. ScPicBeacon — Relay beacon tower igniting with signal arcs (Lantern Reach, Cinder) + pulsing core.
    2. ScPicEdge   — Blind Spot static wall parting before the freighter (Threshold, Inside) + pulsing rift.

  Slice SL_SPICS2 (scene_pic2.inc):
    3. ScPicSeal   — SEAL ending: empty freighter departing into deep space while vigil beacon pulses.
    4. ScPicOpen   — OPEN ending: static wall breaking into radiant star-rays across the galaxy.

Each picture is 12 columns of 48 bytes (576 B), bottom-up (row 47..0) for
RAM_PIC indices 32..79 (rows 48..79 hold 4 lines of 24-column narrative text).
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


def pic_wreck():
    """SPIC_WRECK (0): Broken derelict hull drifting through debris + blinking distress beacon."""
    lit, dot, clear, rect, clear_rect, hline, vline, box = canvas()
    box(0, 0, 95, 47)
    # Sparse deep-space stars & tumbling debris flecks
    for x, y in ((7, 6), (16, 13), (24, 5), (39, 8), (64, 6), (82, 10), (88, 22),
                 (10, 35), (22, 41), (47, 42), (71, 39), (86, 36)):
        dot(x, y)
    # Floating hull fragments / asteroids
    for rx, ry in ((14, 24), (27, 34), (74, 27), (81, 18)):
        rect(rx, ry, rx + 3, ry + 2)
        clear(rx + 1, ry + 1)
    # Broken tilted derelict ship hull (left half + split bow drifting right)
    for dy, (x0, x1) in enumerate((
        (34, 48), (30, 52), (27, 54), (25, 55), (24, 53), (25, 50),
        (28, 49), (32, 46), (36, 44),
    )):
        hline(x0, x1, 18 + dy)
    # Jagged breach & exposed ribs in hull
    for y in range(20, 26, 2):
        for x in range(30, 48, 3):
            clear(x, y)
    # Torn bow section drifting apart on right
    for dy, (x0, x1) in enumerate(((59, 66), (58, 70), (57, 72), (59, 71), (62, 68))):
        hline(x0, x1, 19 + dy)
    clear_rect(63, 20, 65, 21)
    # Bent comms antenna sticking up from wreck
    vline(42, 10, 17)
    hline(39, 45, 13)
    # Blinking distress beacon cleanly above antenna: col 5 (x=40..47), rows 7..9, bits $38
    clear_rect(40, 7, 47, 9)
    return lit, (5, 7, 0x38, 3)


def pic_beacon():
    """SPIC_BEACON (1): Relay beacon spire igniting with expanding wave arcs + pulsing core."""
    lit, dot, clear, rect, clear_rect, hline, vline, box = canvas()
    box(0, 0, 95, 47)
    for x, y in ((8, 7), (18, 12), (26, 5), (70, 6), (81, 11), (88, 19), (12, 30), (84, 32)):
        dot(x, y)
    # Expanding radio signal arcs around spire top (centre x=48, y=14)
    cx, cy = 48, 14
    for r2_lo, r2_hi in ((100, 125), (260, 295), (520, 565)):
        for y in range(3, 32):
            for x in range(10, 86):
                d2 = (x - cx) ** 2 + (y - cy) ** 2
                if r2_lo <= d2 <= r2_hi and abs(x - cx) > 6:
                    dot(x, y)
    # Beacon lattice spire rising from asteroid base
    for y in range(19, 42):
        w = 2 + (y - 19) // 4
        vline(48 - w, y, y)
        vline(48 + w, y, y)
        if y % 4 == 0:
            hline(48 - w, 48 + w, y)
    # Dish crown
    hline(42, 54, 18)
    hline(44, 52, 19)
    # Rocky horizon base
    hline(12, 84, 42)
    hline(6, 90, 44)
    for x in range(8, 88, 5):
        dot(x, 43)
    # Pulsing beacon core in clear zone above crown: col 6 (x=48..55), rows 12..15, bits $E0
    clear_rect(48, 12, 55, 15)
    return lit, (6, 12, 0xE0, 4)


def pic_edge():
    """SPIC_EDGE (2): Blind Spot static wall parting before the freighter + pulsing rift."""
    lit, dot, clear, rect, clear_rect, hline, vline, box = canvas()
    box(0, 0, 95, 47)
    # Left side: calm starfield + player's freighter approaching the wall
    for x, y in ((7, 8), (16, 14), (25, 6), (11, 34), (28, 39), (36, 11)):
        dot(x, y)
    # Freighter silhouette facing right toward the static wall
    for dy, (x0, x1) in enumerate(((14, 23), (12, 27), (11, 31), (11, 33), (12, 29), (14, 24))):
        hline(x0, x1, 21 + dy)
    hline(7, 10, 23)  # engine trail
    hline(5, 9, 24)
    # Right side (x >= 56): dense Blind Spot static wall with a vertical rift opening
    for y in range(3, 45):
        for x in range(56, 93):
            if 44 <= x <= 55:
                continue
            if ((x * 7 + y * 13) ^ (x * y)) & 3 == 0:
                dot(x, y)
    # Glowing boundary curve at x=54..55
    for y in range(4, 44, 2):
        dot(54, y)
        dot(55, y + 1)
    # Pulsing temporal rift aperture: col 6 (x=48..55) -> put cleanly in col 5 (x=40..47), rows 20..26, bits $3C
    clear_rect(40, 20, 47, 26)
    return lit, (5, 20, 0x3C, 7)


def pic_seal():
    """SPIC_SEAL (3): SEAL ending — empty ship departing while vigil light pulses inside static."""
    lit, dot, clear, rect, clear_rect, hline, vline, box = canvas()
    box(0, 0, 95, 47)
    # Left half: dense sealed static chamber containing the lone vigil light
    for y in range(4, 44):
        for x in range(4, 44):
            if (x - 24) ** 2 + (y - 24) ** 2 <= 64:
                continue
            if ((x * 5 + y * 11) ^ (x + y)) & 3 == 0:
                dot(x, y)
    # Circular seal ring around vigil chamber
    for y in range(14, 35):
        for x in range(14, 35):
            d2 = (x - 24) ** 2 + (y - 24) ** 2
            if 75 <= d2 <= 105:
                dot(x, y)
    # Right half: open stars & small empty freighter coasting away to the right
    for x, y in ((52, 8), (64, 5), (77, 11), (87, 7), (56, 36), (71, 40), (85, 34)):
        dot(x, y)
    # Departing freighter at x=66..80
    for dy, (x0, x1) in enumerate(((68, 74), (66, 78), (65, 81), (66, 78), (68, 74))):
        hline(x0, x1, 21 + dy)
    for x in range(46, 63, 4):
        hline(x, x + 1, 23)
    # Pulsing vigil light inside seal ring: col 3 (x=24..31), rows 22..25, bits $E0
    clear_rect(24, 22, 31, 25)
    return lit, (3, 22, 0xE0, 4)


def pic_open():
    """SPIC_OPEN (4): OPEN ending — static broken, bright rays radiating across all 256 quadrants."""
    lit, dot, clear, rect, clear_rect, hline, vline, box = canvas()
    box(0, 0, 95, 47)
    cx, cy = 48, 24
    # Radiating rays of tomorrow's news pouring out from centre
    for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1), (2, 1), (-2, 1), (2, -1), (-2, -1),
                   (1, 1), (-1, 1), (1, -1), (-1, -1)):
        for k in range(8, 44):
            x = cx + (dx * k) // 2
            y = cy + (dy * k) // 2
            if 3 <= x <= 92 and 3 <= y <= 44:
                dot(x, y)
    # Outer ring of lit relay stars
    for x, y in ((14, 10), (82, 10), (14, 38), (82, 38), (48, 6), (48, 42), (10, 24), (86, 24)):
        rect(x - 1, y - 1, x + 1, y + 1)
    # Clear centre core for pulsing bright star: col 6 (x=48..55), rows 21..26, bits $F8
    clear_rect(48, 21, 55, 26)
    return lit, (6, 21, 0xF8, 6)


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


def emit_slice(path, items):
    with open(path, "w") as f:
        f.write("; Made by tools/scene_pic.py. Do not edit.\n")
        for prefix, label, lit, (lc, lt, lb, lr) in items:
            f.write(f"{prefix}_COL = {lc}\n{prefix}_TOP = {lt}\n{prefix}_BITS = ${lb:02X}\n{prefix}_ROWS = {lr}\n")
        for prefix, label, lit, _ in items:
            f.write(f"{label}\n")
            for col in columns(lit):
                for i in range(0, 48, 16):
                    f.write("        .byte " + ",".join(f"${v:02X}" for v in col[i:i + 16]) + "\n")


def main(path1, path2):
    emit_slice(path1, [
        ("SL0", "ScPicWreck", *pic_wreck()),
        ("SL1", "ScPicBeacon", *pic_beacon()),
        ("SL2", "ScPicEdge", *pic_edge()),
    ])
    emit_slice(path2, [
        ("SL3", "ScPicSeal", *pic_seal()),
        ("SL4", "ScPicOpen", *pic_open()),
    ])


if __name__ == "__main__":
    main(*sys.argv[1:])
