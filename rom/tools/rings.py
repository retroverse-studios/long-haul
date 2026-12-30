"""The rings' tables (src/rings.inc): python3 tools/rings.py OUT.inc

As m0/jump/tools/tables.py has them. For a ring whose half-width is w dots of
playfield (1-20), by p = 20 - w, the leftmost lit dot of the left half: Side
is that dot alone, and Span every dot from it to the middle. The playfield is
reflected. The left half's 20 dots, from the left: PF0 bits 4-7, PF1 bits
7-0, PF2 bits 0-7. RingGrey is the greys that run along the lines.
"""
import sys


def pf(dots):
    a = b = c = 0
    for p in dots:
        if p < 4:
            a |= 1 << (4 + p)
        elif p < 12:
            b |= 1 << (11 - p)
        else:
            c |= 1 << (p - 12)
    return a, b, c


def main(path):
    with open(path, "w") as f:
        def table(name, vals):
            f.write(name + "\n        .byte " + ",".join(f"${v:02X}" for v in vals) + "\n")
        f.write("; Made by tools/rings.py. Do not edit.\n")
        for name, to in (("Side", lambda p: p + 1), ("Span", lambda p: 20)):
            cols = [pf(range(p, to(p))) for p in range(20)]
            for k in range(3):
                table(f"{name}{k}", [c[k] for c in cols])
        table("RingGrey", [2, 4, 6, 8, 10, 12, 14, 14, 14, 12, 10, 8, 6, 4, 2, 2])


if __name__ == "__main__":
    main(sys.argv[1])
