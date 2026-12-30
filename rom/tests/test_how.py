"""How to play, on one page, from the title's menu, and the QR code that opens the manual.

    python3 tests/test_how.py          (make test)

From our Fortune Machines. What the display chip is sent is compared with
tools/how.py, dot by dot and colour by colour, on every line of the page, with
the display set to scanlines and to flicker. Down draws the manual's code, and
its squares are compared too; if zbarimg is here, it reads them. Fire and the
stick go back. The page is entered and left many times, before a game and in
the middle of one, and every frame is 262 lines.
"""
import os
import shutil
import subprocess
import sys
import tempfile

from rig import ROM_DIR, ROOM_TITLE, Rom, as_seen, report

sys.path.insert(0, os.path.join(ROM_DIR, "tools"))
import how                               # noqa: E402

GRP0, GRP1, COLUP0, COLUP1 = 0x1B, 0x1C, 0x06, 0x07
PF0, PF1, PF2, RESP0, HMP0, HMOVE = 0x0D, 0x0E, 0x0F, 0x10, 0x20, 0x2A
ROOM_HOW = 9


def sent(g):
    """What one frame sends the display chip: [[(cycle, register, value)] for each line]."""
    out, m, write = {}, g.m, g.m.write

    def spy(addr, v):
        if not addr & 0x1080:
            out.setdefault(m.clk // 76, []).append((m.clk % 76, addr & 0x3F, v))
        write(addr, v)
    m.write = spy
    g.frame()
    del m.write
    return [w for _, w in sorted(out.items())]


def squares(g):
    """The QR code, from what the display chip is sent: rows of True for dark, from the top."""
    lines = [w for w in ([(c, r, v) for c, r, v in line if r in (PF0, PF1, PF2)] for line in sent(g)) if len(w) == 6]
    want = {((7, PF0), (14, PF1), (21, PF2), (32, PF0), (42, PF1), (53, PF2))}
    assert len(lines) == 145 and {tuple((c, r) for c, r, _ in w) for w in lines} == want, len(lines)
    out = []
    for k in range(0, 145, 5):
        assert all(w == lines[k] for w in lines[k:k + 5])
        v = [b for _, _, b in lines[k]]
        row = []
        for a, b, c in (v[:3], v[3:]):
            row += [a >> i & 1 for i in range(4, 8)] + [b >> i & 1 for i in range(7, -1, -1)] + [c >> i & 1 for i in range(8)]
        out.append([bool(x) for x in row[5:34]])
        assert not any(row[:5] + row[34:])
    return out


def read(dark):
    """What a phone would make of it."""
    n = len(dark) + 8
    with tempfile.TemporaryDirectory() as d:
        p = os.path.join(d, "code.pgm")
        with open(p, "wb") as f:
            f.write(b"P5 %d %d 255\n" % (n * 8, n * 8))
            for y in range(n * 8):
                f.write(bytes(0 if 0 <= y // 8 - 4 < n - 8 and 0 <= x // 8 - 4 < n - 8 and dark[y // 8 - 4][x // 8 - 4]
                              else 255 for x in range(n * 8)))
        return subprocess.run(["zbarimg", "-q", "--raw", p], capture_output=True, text=True).stdout.strip()


def place(lines):
    """Where player 0 is, in dots from its place in the first line: the moves since it was put there."""
    move, x = 0, None
    for w in lines:
        for _, r, v in w:
            if r == RESP0:
                x = 0
            elif r == HMP0:
                move = (v >> 4) - 16 * (v >> 7)
            elif r == HMOVE and x is not None:
                x -= move
    return x


def page_ok(g, dots, ink):
    """One frame of the page against the picture: what is wrong, or None."""
    strips = [[int(r[s:s + 8].replace(".", "0").replace("#", "1"), 2) for s in range(0, 96, 8)] for r in dots]
    swapped = g.z("flicker") and not g.z("frame") & 1      # the frame about to be drawn is the next one
    lines = []
    for w in sent(g):
        gr = [v for _, r, v in w if r in (GRP0, GRP1)]
        if len(gr) == 6:
            lines.append((gr, [(c, v) for c, r, v in w if r in (COLUP0, COLUP1)], tuple(c for c, r, _ in w if r in (GRP0, GRP1))))
    if len(lines) != 160:
        return f"{len(lines)} lines"
    a, b = (1, 0) if swapped else (0, 1)
    if len({x[2] for x in lines[a::2]}) != 1 or len({x[2] for x in lines[b::2]}) != 1:
        return "out of step"
    for y in range(80):
        even, odd = lines[y * 2 + a], lines[y * 2 + b]
        if even[0] != strips[y][0::2] or odd[0] != strips[y][1::2]:
            return f"row {y}"
        if [v for _, v in odd[1]] != [ink[y]] * 2 or max(c for c, _ in odd[1]) >= 36 or even[1]:
            return f"the colour of row {y}: {odd[1]}"
    return None


def enter(g, r=None):
    """From the title to the page, by its menu."""
    while g.z("tsel") + (0 if g.z("hasgame") else 1) != 4:
        g.press("D")
        g.until(g.title_ready, 120, "the title")
    if r is not None:
        r.append((g.text(74) == as_seen("> HOW TO PLAY".ljust(24)), f"the menu: \"{g.text(74).strip()}\""))
    g.press(fire=True)
    g.until(lambda: g.z("room") == ROOM_HOW and not g.z("clearing"), 40, "the page")
    g.frames(2)


def main():
    r, g = [], Rom()
    dots, ink = how.page(os.path.join(ROM_DIR, "words", "how.txt"))
    backs = [{"fire": True}, {"stick": "U"}, {"stick": "L"}, {"stick": "R"}, {"reset": True}, {"select": True}]
    codes = set()
    for flicker in (0, 1):
        bad = []
        for i in range(6):
            if i == 3 and not g.z("hasgame"):           # and from the middle of a game
                g.press(reset=True)
                g.until(g.chart_ready, 300, "the chart")
                g.press(reset=True)
            g.until(g.title_ready, 300, "the title")
            g.poke("flicker", flicker)
            g.until(g.title_ready, 300, "the title, drawn again")
            enter(g, r if i == 0 and not flicker else None)
            for _ in range(4):
                bad.append(page_ok(g, dots, ink))
            g.press("D")                                # the code for the manual, and back from it to the page
            g.frames(1 + i % 3)
            dark = squares(g)
            codes.add(tuple(map(tuple, dark)))
            g.press(**(backs + [{"stick": "D"}])[(i + 1) % 7])
            g.frames(2)
            bad.append(page_ok(g, dots, ink))
            g.press(**backs[i])
            g.until(g.title_ready, 300, "the title again")
        bad = [b for b in bad if b]
        r.append((not bad, f"the page {'with flicker' if flicker else 'in scanlines'}, 6 times in and out: every dot and colour {bad[:3]}"))
    r.append((codes == {tuple(map(tuple, how.code()))}, "the manual's code, every square"))
    if shutil.which("zbarimg"):
        got, want = read(dark), how.SITE + how.MANUAL
        r.append((got == want, f"it reads {got}"))
    else:
        r.append((True, "zbarimg is not here: the code was compared, not read"))
    r.append((g.z("room") == ROOM_TITLE, "and back at the title"))
    g.finish(r)
    report(r)


if __name__ == "__main__":
    main()
