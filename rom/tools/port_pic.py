"""The port's still picture, 96 dots by 64, one colour, and its light.

    python3 tools/port_pic.py build/gen/port_pic.inc [preview.png]

A dock seen from the side: the freighter on its pad, a gantry beside it,
the port's towers behind with their windows, the ground in dot-pattern
shading, and a mast with a beacon on top: the one thing that moves
(SPEC, "Screens": a still picture with one moving thing). The beacon is
LIGHT_ROWS rows of one byte column, LIGHT_COL; port.inc blinks it.

PortPic: twelve columns of 64 bytes, each column's bytes from row 63 up to
row 0, as the kit's picture keeps them (kit_fixed.inc: index y is row 79 - y,
and rows 0-63 are indices 79 down to 16). Bit 7 is the column's left dot.
"""
import sys

W, H = 96, 64
LIGHT_COL = 11                         # the beacon: dots 89-91 of byte column 11
LIGHT_TOP = 6
LIGHT_BITS = 0x70
LIGHT_ROWS = 3


def picture():
    lit = set()

    def dot(x, y):
        if 0 <= x < W and 0 <= y < H:
            lit.add((x, y))

    def rect(x0, y0, x1, y1):
        for y in range(y0, y1 + 1):
            for x in range(x0, x1 + 1):
                dot(x, y)

    def hline(x0, x1, y):
        rect(x0, y, x1, y)

    def vline(x, y0, y1):
        rect(x, y0, x, y1)

    # stars, a few
    for x, y in ((3, 4), (14, 2), (27, 7), (41, 3), (52, 9), (60, 2), (71, 6), (80, 3), (37, 12), (8, 14)):
        dot(x, y)

    # the towers behind: outlines, windows in rows
    for x0, x1, top in ((2, 13, 22), (16, 23, 14), (26, 37, 26), (66, 77, 18), (80, 87, 28)):
        vline(x0, top, 47)
        vline(x1, top, 47)
        hline(x0, x1, top)
        for y in range(top + 3, 46, 4):
            for x in range(x0 + 2, x1 - 1, 3):
                dot(x, y)
    vline(19, 9, 13)                     # an aerial

    # the mast and its beacon (the beacon is drawn by port.inc)
    vline(90, LIGHT_TOP + LIGHT_ROWS + 1, 47)
    for y in range(LIGHT_TOP + LIGHT_ROWS + 3, 47, 5):
        hline(89, 91, y)

    # the gantry: a lattice beside the pad
    vline(41, 20, 47)
    vline(46, 20, 47)
    for y in range(20, 47, 6):
        hline(41, 46, y)
        for i in range(6):
            dot(41 + i, y + i)
    hline(46, 54, 24)                    # its arm, over the ship

    # the freighter on its pad: a long hull, a cab, struts. What is behind
    # it is cleared first, so the towers do not show through its plating.
    hull = list(zip(range(30, 42), ((52, 62), (50, 66), (49, 70), (48, 73), (48, 74), (48, 75),
                                    (48, 75), (48, 74), (49, 72), (50, 70), (52, 66), (55, 62))))
    for y, (x0, x1) in hull:
        for x in range(x0 - 1, x1 + 2):
            lit.discard((x, y))
    for y, (x0, x1) in hull:
        hline(x0, x1, y)
    for y in range(32, 40, 2):           # its hull's plating: a dark line every other row
        for x in range(51, 72, 2):
            lit.discard((x, y))
    rect(70, 33, 72, 35)                 # the cab's window, dark
    for x, y in ((70, 33), (71, 33), (72, 33), (70, 34), (71, 34), (72, 34), (70, 35), (71, 35), (72, 35)):
        lit.discard((x, y))
    for x in (53, 58, 64, 68):           # the struts
        vline(x, 42, 46)
    hline(47, 78, 47)                    # the pad

    # the ground: rows of dots, further apart toward the horizon
    hline(0, W - 1, 48)
    for y, step in ((50, 8), (52, 6), (55, 4), (59, 3), (63, 2)):
        for x in range((y * 3) % step, W, step):
            dot(x, y)
    return lit


def light():
    return {(x, y) for y in range(LIGHT_TOP, LIGHT_TOP + LIGHT_ROWS)
            for x in range(LIGHT_COL * 8, LIGHT_COL * 8 + 8) if LIGHT_BITS & (0x80 >> (x % 8))}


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


def main(path, preview=None):
    lit = picture()
    with open(path, "w") as f:
        f.write("; Made by tools/port_pic.py. Do not edit.\n")
        f.write(f"LIGHT_COL = {LIGHT_COL}\nLIGHT_TOP = {LIGHT_TOP}\nLIGHT_BITS = ${LIGHT_BITS:02X}\nLIGHT_ROWS = {LIGHT_ROWS}\n")
        f.write("        ALIGN 64\nPortPic\n")
        for c, col in enumerate(columns(lit)):
            for i in range(0, 64, 16):
                f.write("        .byte " + ",".join(f"${v:02X}" for v in col[i:i + 16]) + "\n")
    if preview:
        from PIL import Image
        im = Image.new("RGB", (W, H))
        for x, y in lit | light():
            im.putpixel((x, y), (110, 200, 110))
        im.resize((W * 6, H * 6), Image.NEAREST).save(preview)


if __name__ == "__main__":
    main(*sys.argv[1:])
