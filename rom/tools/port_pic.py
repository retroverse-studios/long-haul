"""The four port hub still pictures (96x64, 1-bit monochrome) and their
animated lights, emitted into two 2K slices:

    python3 tools/port_pic.py build/gen/port_pic1.inc build/gen/port_pic2.inc

  Slice SL_PICS1 (port_pic1.inc):
    0. PortPic  — Docking pad: freighter, gantry, towers, relay beacon mast.
    1. ExchPic  — Exchange hall: cargo crates, overhead crane, price ticker board.
  Slice SL_PICS2 (port_pic2.inc):
    2. YardPic  — Services / Yard hangar: arched ribs, hull bay, fuel tanks, welding spark.
    3. BarPic   — Spaceport bar: starry viewport, counter, stools, hanging lamps, blinking neon sign.

Each picture is 12 columns of 64 bytes (768 B), stored bottom-up (row 63..0)
for kit_fixed.inc's RAM_PIC layout (rows 0..63 sit at column indices 79..16).
"""
import sys

W, H = 96, 64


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


def pic_dock():
    """Place 0: Concourse / Docking Pad (original port scene + relay beacon)."""
    lit, dot, clear, rect, clear_rect, hline, vline, box = canvas()
    for x, y in ((3, 4), (14, 2), (27, 7), (41, 3), (52, 9), (60, 2), (71, 6), (80, 3), (37, 12), (8, 14)):
        dot(x, y)
    for x0, x1, top in ((2, 13, 22), (16, 23, 14), (26, 37, 26), (66, 77, 18), (80, 87, 28)):
        vline(x0, top, 47)
        vline(x1, top, 47)
        hline(x0, x1, top)
        for y in range(top + 3, 46, 4):
            for x in range(x0 + 2, x1 - 1, 3):
                dot(x, y)
    vline(19, 9, 13)
    # Relay beacon mast (animated light at col 11, rows 6..8, bits $70)
    vline(90, 10, 47)
    for y in range(12, 47, 5):
        hline(89, 91, y)
    # Gantry
    vline(41, 20, 47)
    vline(46, 20, 47)
    for y in range(20, 47, 6):
        hline(41, 46, y)
        for i in range(6):
            dot(41 + i, y + i)
    hline(46, 54, 24)
    # Freighter on pad
    hull = list(zip(range(30, 42), ((52, 62), (50, 66), (49, 70), (48, 73), (48, 74), (48, 75),
                                    (48, 75), (48, 74), (49, 72), (50, 70), (52, 66), (55, 62))))
    for y, (x0, x1) in hull:
        clear_rect(x0 - 1, y, x1 + 1, y)
    for y, (x0, x1) in hull:
        hline(x0, x1, y)
    for y in range(32, 40, 2):
        for x in range(51, 72, 2):
            clear(x, y)
    clear_rect(70, 33, 72, 35)
    for x in (53, 58, 64, 68):
        vline(x, 42, 46)
    hline(47, 78, 47)
    # Ground stipple
    hline(0, W - 1, 48)
    for y, step in ((50, 8), (52, 6), (55, 4), (59, 3), (63, 2)):
        for x in range((y * 3) % step, W, step):
            dot(x, y)
    return lit, (11, 6, 0x70, 3)


def pic_exchange():
    """Place 1: Exchange / Market Hall — price board, cargo crates, overhead crane."""
    lit, dot, clear, rect, clear_rect, hline, vline, box = canvas()
    # Hall ceiling truss & pillars
    hline(0, 95, 2)
    hline(0, 95, 6)
    for x in range(2, 94, 8):
        vline(x, 2, 6)
        dot(x + 2, 4)
        dot(x + 4, 4)
    for x in (4, 8, 87, 91):
        vline(x, 6, 50)
    # Central overhead price board (hanging from ceiling; stops at x=63 so col 8 ticker is clear)
    vline(28, 6, 12)
    vline(59, 6, 12)
    box(24, 12, 63, 31)
    # Board rows (simulated ticker bars + digits)
    for y in (16, 20, 24, 28):
        hline(27, 35, y)
        for x in range(39, 60, 4):
            hline(x, x + 2, y)
            if (x + y) % 8 == 0:
                dot(x + 1, y - 1)
    # Animated ticker indicator lamp beside board: col 8 (x=64..71), rows 15..17, bits $38 (clear zone)
    clear_rect(64, 15, 71, 17)
    # Stacked cargo crates on left & right floor
    crates = [
        (11, 39, 24, 50), (26, 42, 36, 50), (14, 30, 24, 38),
        (58, 41, 70, 50), (72, 37, 84, 50), (74, 28, 83, 36),
    ]
    for x0, y0, x1, y1 in crates:
        clear_rect(x0, y0, x1, y1)
        box(x0, y0, x1, y1)
        # Diagonal brace across crate
        dx, dy = x1 - x0, y1 - y0
        for i in range(1, min(dx, dy)):
            dot(x0 + i, y0 + i)
    # Trading desk & terminal in centre foreground
    clear_rect(38, 43, 56, 50)
    box(38, 43, 56, 50)
    hline(40, 54, 46)
    # Desk console
    box(43, 38, 51, 43)
    hline(45, 49, 40)
    # Floor perspective grid
    hline(0, 95, 51)
    for y, step in ((54, 10), (57, 8), (60, 6), (63, 4)):
        for x in range((y * 2) % step, W, step):
            dot(x, y)
    return lit, (8, 15, 0x38, 3)


def pic_yard():
    """Place 2: Services / Dockyard Hangar — ribbed bay, hoist, fuel tanks, weld spark."""
    lit, dot, clear, rect, clear_rect, hline, vline, box = canvas()
    # Curved hangar roof ribs
    for x in range(0, 96):
        arch = int(((x - 48) ** 2) / 140)
        y = 3 + arch
        if y < 22:
            dot(x, y)
            if x % 12 == 0:
                vline(x, y, 50)
    # Fuel storage tanks on the left
    for tx in (8, 18):
        box(tx, 24, tx + 7, 49)
        hline(tx + 1, tx + 6, 23)
        for y in (29, 36, 43):
            hline(tx + 1, tx + 6, y)
    # Fuel pipe running to ship bay
    hline(25, 40, 44)
    hline(25, 40, 46)
    # Overhead crane & hoist cable over freighter
    hline(32, 86, 13)
    hline(32, 86, 15)
    for x in range(34, 86, 6):
        dot(x, 14)
    rect(55, 13, 61, 17)
    vline(58, 18, 24)
    hline(55, 61, 24)
    # Freighter hull in repair clamps (larger close-up)
    hull = list(zip(range(30, 46), (
        (42, 68), (39, 73), (37, 77), (35, 80), (34, 82), (34, 83),
        (34, 83), (34, 83), (35, 82), (36, 80), (38, 77), (40, 74),
        (43, 70), (46, 66), (48, 63), (50, 60),
    )))
    for y, (x0, x1) in hull:
        clear_rect(x0 - 1, y, x1 + 1, y)
        hline(x0, x1, y)
    for y in range(33, 43, 3):
        for x in range(40, 78, 3):
            clear(x, y)
    # Hull gantry clamps
    for cx in (44, 72):
        vline(cx, 44, 50)
        vline(cx + 2, 44, 50)
    # Hangar floor deck
    hline(0, 95, 51)
    for y in (55, 59, 63):
        for x in range(0, 96, 6):
            hline(x, x + 2, y)
    # Animated welding spark between hoist and hull: col 7 (x=56..63), rows 26..28, bits $54 (clear zone)
    clear_rect(56, 26, 63, 28)
    return lit, (7, 26, 0x54, 3)


def pic_bar():
    """Place 3: Spaceport Bar / Cantina — starry viewport, counter, stools, neon sign."""
    lit, dot, clear, rect, clear_rect, hline, vline, box = canvas()
    # Wide panoramic viewport looking out onto stars & distant crescent planet
    box(6, 5, 62, 29)
    for x, y in ((11, 9), (19, 14), (25, 8), (33, 18), (40, 10), (47, 15), (54, 9), (58, 22), (14, 24), (29, 25)):
        dot(x, y)
    # Distant ringed planet through the window
    for dy in range(-4, 5):
        for dx in range(-4, 5):
            if dx * dx + dy * dy <= 16 and not (dx * dx + dy * dy <= 9 and dx > 0):
                dot(48 + dx, 18 + dy)
    hline(41, 55, 19)
    # Neon sign frame on right wall (animated glowing bars inside: col 9, rows 9..13, bits $7E)
    box(69, 7, 89, 17)
    # Hanging lamps over the bar counter
    for lx in (20, 42):
        vline(lx, 0, 11)
        hline(lx - 2, lx + 2, 12)
        hline(lx - 3, lx + 3, 13)
    # Bottle shelves behind right bar
    for sy in (24, 31):
        hline(66, 92, sy)
        for bx in range(68, 91, 4):
            vline(bx, sy - 4, sy - 1)
            dot(bx, sy - 5)
    # Long bar counter
    clear_rect(4, 38, 91, 51)
    hline(4, 91, 38)
    hline(4, 91, 40)
    vline(4, 38, 51)
    vline(91, 38, 51)
    # Counter vertical panelling
    for x in range(10, 90, 8):
        vline(x, 41, 51)
    # Glasses on the bar
    for gx in (15, 34, 55, 76):
        vline(gx, 35, 37)
        vline(gx + 2, 35, 37)
        hline(gx, gx + 2, 37)
    # Bar stools in front
    for sx in (14, 30, 46, 62, 78):
        hline(sx - 3, sx + 3, 47)
        hline(sx - 2, sx + 2, 48)
        vline(sx, 49, 58)
        hline(sx - 2, sx + 2, 58)
    # Floor horizon & tiles
    hline(0, 95, 52)
    for y, step in ((56, 8), (60, 6), (63, 4)):
        for x in range(0, W, step):
            dot(x, y)
    return lit, (9, 10, 0x7E, 4)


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
        f.write("; Made by tools/port_pic.py. Do not edit.\n")
        for prefix, label, lit, (lc, lt, lb, lr) in items:
            f.write(f"{prefix}_COL = {lc}\n{prefix}_TOP = {lt}\n{prefix}_BITS = ${lb:02X}\n{prefix}_ROWS = {lr}\n")
        for prefix, label, lit, _ in items:
            f.write(f"        ALIGN 64\n{label}\n")
            for col in columns(lit):
                for i in range(0, 64, 16):
                    f.write("        .byte " + ",".join(f"${v:02X}" for v in col[i:i + 16]) + "\n")


def main(path1, path2):
    p0 = pic_dock()
    p1 = pic_exchange()
    p2 = pic_yard()
    p3 = pic_bar()
    emit_slice(path1, [("L0", "PortPic", p0[0], p0[1]), ("L1", "ExchPic", p1[0], p1[1])])
    emit_slice(path2, [("L2", "YardPic", p2[0], p2[1]), ("L3", "BarPic", p3[0], p3[1])])


if __name__ == "__main__":
    main(*sys.argv[1:])
