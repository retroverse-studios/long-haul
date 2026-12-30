"""Illustrated 96x40 Title Screen banner (1-bit monochrome) + animated beacon star,
emitted into build/gen/title_pic.inc for SL_TPIC (slice 26):

    python3 tools/title_pic.py build/gen/title_pic.inc

Shows:
  - Bold custom 7-pixel-tall pixel art "LONG HAUL" title across the upper sky
  - Subtle star-chart framing rules and starfield
  - A long-haul freighter banking across a curved planetary horizon with thruster wake
  - A distant relay beacon spire on the planet limb with a twinkling light

Stored as 12 columns of 40 bytes (480 B), bottom-up (row 39..0) for RAM_PIC
indices 40..79 (leaving rows 40..79 clear for the 5-row Title menu below).
"""
import math
import sys

W, H = 96, 40

# Bold 6x7 pixel glyphs for "LONG HAUL" (clean, crisp 1-bit title lettering)
GLYPHS = {
    "L": [
        "110000",
        "110000",
        "110000",
        "110000",
        "110000",
        "111111",
        "111111",
    ],
    "O": [
        "011110",
        "110011",
        "110011",
        "110011",
        "110011",
        "110011",
        "011110",
    ],
    "N": [
        "110011",
        "111011",
        "111111",
        "111111",
        "110111",
        "110011",
        "110011",
    ],
    "G": [
        "011110",
        "110011",
        "110000",
        "110111",
        "110011",
        "110011",
        "011110",
    ],
    "H": [
        "110011",
        "110011",
        "110011",
        "111111",
        "110011",
        "110011",
        "110011",
    ],
    "A": [
        "011110",
        "110011",
        "110011",
        "111111",
        "110011",
        "110011",
        "110011",
    ],
    "U": [
        "110011",
        "110011",
        "110011",
        "110011",
        "110011",
        "110011",
        "011110",
    ],
    " ": [
        "0000",
        "0000",
        "0000",
        "0000",
        "0000",
        "0000",
        "0000",
    ],
}


def pic_title():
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

    # Top & bottom subtle frame rules with corner ticks
    hline(2, 93, 0)
    hline(2, 93, 39)
    vline(1, 1, 4)
    vline(94, 1, 4)
    vline(1, 35, 38)
    vline(94, 35, 38)

    # Draw "LONG HAUL" centered at y = 3..9 (8*6 + 7*2 + 4 = 66 px -> x0 = 15)
    x = 15
    for ch in "LONG HAUL":
        g = GLYPHS[ch]
        for dy, row in enumerate(g):
            for dx, c in enumerate(row):
                if c == "1":
                    dot(x + dx, 3 + dy)
        x += len(g[0]) + 2

    # Thin star-chart divider rule under title
    hline(12, 83, 12)
    dot(10, 12)
    dot(85, 12)

    # Starfield in mid sky
    for sx, sy in (
        (5, 5), (8, 9), (90, 6), (87, 10),
        (7, 16), (18, 15), (31, 17), (47, 15), (63, 16), (76, 15), (89, 17),
        (12, 22), (24, 20), (69, 21), (88, 23),
        (6, 27), (91, 28),
    ):
        dot(sx, sy)

    # Curved planetary horizon rising across bottom (centre at x=48, y=104, r=76)
    cx, cy, r = 48, 104, 76
    for px in range(2, 94):
        dx = px - cx
        val = r * r - dx * dx
        if val > 0:
            hy = int(round(cy - math.sqrt(val)))
            if 26 <= hy <= 38:
                dot(px, hy)
                if hy + 1 <= 38:
                    dot(px, hy + 1)
                # Subtle surface contour / band below horizon
                if hy + 4 <= 38 and (px % 4) in (0, 1):
                    dot(px, hy + 4)
                if hy + 7 <= 38 and (px % 3) == 0:
                    dot(px, hy + 7)

    # Relay beacon spire on right planet limb (x=78, rising from horizon y=31 up to y=20)
    vline(78, 20, 31)
    hline(76, 80, 25)
    hline(75, 81, 30)
    # Clear animated beacon light area at col 9 (x=72..79), rows 17..19 so blink never punches spire
    clear_rect(72, 17, 79, 19)

    # Long-haul freighter banking right across centre sky (x=28..58, y=15..23 — cleanly in Zone 8!)
    # Thruster wake lines trailing left
    hline(14, 26, 20)
    hline(18, 26, 22)
    dot(10, 20)
    dot(13, 22)
    # Engine housing (left)
    rect(27, 18, 31, 23)
    clear(28, 20)
    clear(28, 21)
    # Cargo spine & twin modular pods
    rect(32, 19, 50, 22)
    # Cargo pod ridges (dark seams)
    for sx in (36, 41, 46):
        clear(sx, 19)
        clear(sx, 22)
    # Upper dorsal fin & comms mast
    hline(33, 40, 18)
    hline(34, 37, 17)
    vline(35, 16, 16)
    # Forward bridge nosecone (right)
    rect(51, 19, 55, 22)
    hline(52, 57, 20)
    hline(52, 58, 21)
    clear(53, 20)   # bridge viewport slit
    clear(54, 20)

    # Animated beacon star above spire: col 9 (x=72..79), rows 17..19, bits $06 (x=77..78)
    # Verify col 9 rows 17..19 are cleared cleanly above so toggling on/off is crisp!
    return lit, (9, 17, 0x06, 3)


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
    lit, (lc, lt, lb, lr) = pic_title()
    with open(path, "w") as f:
        f.write("; Made by tools/title_pic.py. Do not edit.\n")
        f.write(f"TL_COL = {lc}\nTL_TOP = {lt}\nTL_BITS = ${lb:02X}\nTL_ROWS = {lr}\n")
        f.write("TitlePic\n")
        for col in columns(lit):
            for i in range(0, H, 10):
                f.write("        .byte " + ",".join(f"${v:02X}" for v in col[i:i + 10]) + "\n")


if __name__ == "__main__":
    main(*sys.argv[1:])
