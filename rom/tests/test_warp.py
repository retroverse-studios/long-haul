"""The jump's departure, and the rings (jump.inc, rings.inc).

    python3 tests/test_warp.py          (make test)

A jump from a chart that has had a moment to itself shows the star the ship
is leaving, at its own size and colour, a size smaller every eight frames,
and then none; a jump made at once shows none. Fire in the departure still
goes straight to the new quadrant. The jump into the blind spot goes through
the rings: every line of their picture is drawn from the bytes this test
works out for itself, then the flash, then the last scene; fire skips them,
and RESET goes to the title.
"""
from rig import GAL, ROOM_CHART, ROOM_QUAD, ROOM_SCENE, ROOM_TITLE, SEED, Rom, as_seen, report

ROOM_RINGS = 8
PF0, PF1, PF2, COLUPF = 0x0D, 0x0E, 0x0F, 0x08
HUE, SIZE = [0x40, 0x10, 0x00, 0x80], [0, 1, 1, 2]


def leave(lab, wait):
    """From H-9 to I-9: the star's size and colour on each frame of the departure."""
    lab.frames(wait)
    lab.press("R")
    lab.press(fire=True)
    out = []
    while not (lab.z("room") == ROOM_QUAD and lab.z("clearing") == 0 and lab.z("phase") == 1):
        lab.frame()
        if lab.z("room") == ROOM_QUAD and lab.z("clearing") == 0 and lab.z("phase") == 0:
            out.append((lab.z("psize"), lab.z("hue")))
    return out


def sent(lab):
    """What one frame sends the playfield: [(line, register, value)]."""
    out, m, write = [], lab.m, lab.m.write

    def spy(addr, v):
        if not addr & 0x1080 and addr & 0x3F in (PF0, PF1, PF2, COLUPF):
            out.append((m.clk // 76, addr & 0x3F, v))
        write(addr, v)
    m.write = spy
    lab.frame()
    del m.write
    return out


def rows(lab):
    """The 64 rows of the rings, by this test's own sums: each the set of lit dots of its left half."""
    a = (lab.z("rph") >> 3 & 3) + 17
    out = []
    for y in range(64):
        d = 31 - y if y < 32 else y - 32
        lit = set()
        for w in range(a, 0, -4):
            if d < 3 * w:
                lit.add(20 - w)
            if d == 3 * w:
                lit |= set(range(20 - w, 20))
                break
        out.append(lit)
    return out


def dots(a, b, c):
    return {p for p in range(20) if (a >> (4 + p) if p < 4 else b >> (11 - p) if p < 12 else c >> (p - 12)) & 1}


def to_rings(lab):
    st = lab.m.e3ram[lab.sym["STATE"]]
    st[lab.sym["SHIP"] + lab.sym["SH_FLAGS"]] = 0x7F
    for n, v in (("shipx", 11), ("shipy", 3), ("curx", 12), ("cury", 3)):
        lab.poke(n, v)
    lab.press(fire=True)
    lab.until(lambda: lab.z("room") == ROOM_RINGS and lab.z("clearing") == 0, 20, "the rings")


def main():
    r = []
    x, y = GAL.parse("H-9")
    star = GAL.galaxy(SEED)[y][x].star
    lab = Rom()
    lab.boot()
    got = leave(lab, 90)
    size, hue = SIZE[star], HUE[star]
    shown = [s for s, h in got if s < 3]
    want = sorted(shown, reverse=True)
    r.append((shown and shown[0] == size and shown == want and shown[-1] == 0 and {h for s, h in got if s < 3} == {hue}
              and got[-1][0] == 3, f"the star of H-9 shrinks away: sizes {shown}, colour ${hue:02X}, then none"))
    lab.until(lab.quad_ready, 300, "I-9")
    lab.back()
    lab.poke("regq", 200)                 # the register somewhere else, as in the middle of a scan
    lab.poke("shipx", x)
    lab.poke("curx", x)
    lab.press("R")
    lab.poke("regq", 200)
    lab.press(fire=True)
    lab.until(lambda: lab.z("room") == ROOM_QUAD and lab.z("clearing") == 0, 30, "the jump")
    lab.frames(4)
    r.append((lab.z("psize") == 3, "with the register elsewhere, no star is shown"))
    lab.press(fire=True)
    lab.until(lab.quad_ready, 200, "the quadrant, skipped to")
    r.append((lab.z("phase") == 3 and lab.z("shipx") == x + 1, "fire in the departure: straight to the quadrant"))
    lab.finish(r)

    lab = Rom()
    lab.boot()
    to_rings(lab)
    lab.frames(4)
    r.append((lab.text(64) == as_seen("INTO THE BLIND SPOT".ljust(24)), f"the rings say \"{lab.text(64).strip()}\""))
    bad, pictures = [], set()
    n = lab.sym["RING_FRAMES"]
    while lab.z("rtime") < n - 2:
        w = sent(lab)
        now = rows(lab)
        pictures.add(lab.z("rph") >> 3 & 3)
        lines = {}
        for line, reg, v in w:
            lines.setdefault(line, {})[reg] = v
        full = [v for _, v in sorted(lines.items()) if len(v) == 4]
        if len(full) != 64:
            bad.append((lab.z("rtime"), len(full)))
        elif [dots(v[PF0], v[PF1], v[PF2]) for v in full] != now:
            bad.append((lab.z("rtime"), [i for i, v in enumerate(full) if dots(v[PF0], v[PF1], v[PF2]) != now[i]][:4]))
    r.append((not bad and pictures == {0, 1, 2, 3}, f"the rings, {n} frames: every row as worked out here {bad[:3]}"))
    lab.until(lab.scene_ready, 300, "the last scene")
    r.append((lab.z("scid") == lab.sym["SC_BLIND"], "then the flash, and the last scene"))
    lab.finish(r)

    lab = Rom()
    lab.boot()
    to_rings(lab)
    lab.frames(20)
    lab.press(fire=True)
    lab.frames(12)
    r.append((lab.z("room") == ROOM_SCENE, "fire skips the rings"))
    lab.finish(r)

    lab = Rom()
    lab.boot()
    to_rings(lab)
    lab.press(reset=True)
    lab.until(lab.title_ready, 200, "the title")
    r.append((lab.z("room") == ROOM_TITLE, "RESET in the rings: the title"))
    lab.finish(r)
    report(r)


if __name__ == "__main__":
    main()
