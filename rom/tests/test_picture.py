"""What the tests of the record and the text cannot see: the picture.

    python3 tests/test_picture.py          (make test)

The quadrant's worlds, station and nebula are switched by three variables
the kernel reads on every line (wmask, smask, nbase), and the count of
worlds by a fourth (wnusiz). They must be off in deep space and the model's
once the ship is there, after a jump as much as after a look. The chart's
dots must sit inside their quadrants, a dot for each charted one with a
port (a world with a market, as the model has it). Fire in
the jump must skip to the quadrant. Two texts
the other tests never reach: the fuel refusal, and a day past 999.
"""
import os

from rig import GAL, ROM_DIR, SEED, Rom, as_seen, report

# The playfield pixel (0-39, 4 clocks each) of each column's dot (chart.inc).
PIX = [5, 7, 9, 11, 14, 16, 18, 20, 23, 25, 27, 29, 32, 34, 36, 38]


def dots_of(b):
    """A row's five bytes (PF1, PF2, then PF0, PF1, PF2 of the right half) as
    the pixels the TIA lights: PF0 bits 4-7, PF1 bit 7 first, PF2 bit 0 first."""
    lit = set()
    for i in range(8):
        if b[0] & (0x80 >> i):
            lit.add(4 + i)
        if b[1] & (1 << i):
            lit.add(12 + i)
        if b[3] & (0x80 >> i):
            lit.add(24 + i)
        if b[4] & (1 << i):
            lit.add(32 + i)
    for i in range(4):
        if b[2] & (0x10 << i):
            lit.add(20 + i)
    return lit


PORTS = {(x, y) for y, row in enumerate(GAL.galaxy(SEED)) for x, q in enumerate(row)
         if any(w.market for w in q.worlds)}


BLIND_PIX = {32, 33, 34}                 # right-half PF2 bits 0-2: static inside M-4..N-5


def dots_ok(lab):
    bad = []
    st = lab.m.e3ram[lab.sym["STATE"]]
    for y in range(16):
        bank = lab.m.e3ram[1 if y < 8 else 2]
        at = lab.sym["CkDots"] - 0xF000 + 8 * (y & 7) + 2
        got = dots_of(bank[at:at + 5])
        want = {PIX[x] for x in range(16)
                if st[lab.sym["CHARTED"] + ((y * 16 + x) >> 3)] & (0x80 >> (x & 7)) and (x, y) in PORTS}
        if y in (3, 4):
            blind = got & BLIND_PIX
            if not blind or (got - BLIND_PIX) != want:
                bad.append(f"row {y + 1}: dots {sorted(got)}, want ports {sorted(want)} + blind static")
        elif got != want:
            bad.append(f"row {y + 1}: dots at {sorted(got)}, want {sorted(want)}")
    return bad


def masks(lab):
    rom = lab.rom                        # NUSIZ1, as the kernel reads it: WorldN[qr_n]
    at = (lab.sym["SL_QUAD"] * 2048) + lab.sym["WorldN"] - 0xF000 + lab.z("qr_n")
    return (lab.z("wmask"), lab.z("smask"), lab.z("nbase") != 0, rom[at])


def want_masks(q):
    n = len(q.worlds)
    return (0xFF if n else 0, 2 if q.station else 0, q.nebula, [0, 0, 2, 6][n])


def main():
    lab = Rom()
    gal = GAL.galaxy(SEED)
    r = []
    lab.boot()

    inside = all(16 + 9 * x <= 4 * p and 4 * p + 3 <= 24 + 9 * x for x, p in enumerate(PIX))
    r.append((inside, "each dot's pixel is inside its quadrant's 9 clocks"))
    bad = dots_ok(lab)
    r.append((not bad, "the chart's dots: ports + visible blind-spot static" + ("; " + "; ".join(bad[:4]) if bad else "")))
    # Verify blind-spot static shimmers over frames, and cursor on M-4 reads SEALED
    pats = set()
    for _ in range(16):
        bank = lab.m.e3ram[1]
        pats.add((bank[lab.sym["CkDots"] - 0xF000 + 3 * 8 + 6] & 7,
                  bank[lab.sym["CkDots"] - 0xF000 + 4 * 8 + 6] & 7))
        lab.frames(1)
    r.append((len(pats) >= 3, f"blind-spot static shimmers across frames ({len(pats)} patterns)"))
    lab.poke("curx", 12)
    lab.poke("cury", 3)
    lab.poke("ldirty", 3)
    lab.until(lab.chart_ready, 120, "M-4 sealed text")
    got = lab.text(lab.sym["ST_ROW"])
    r.append((got == as_seen("CHART M-4 SEALED".ljust(24)), f"blind spot cursor reads SEALED: \"{got}\""))
    # Verify SH_TANK upgrades chart max fuel display from /20 to /30
    st = lab.m.e3ram[lab.sym["STATE"]]
    st[lab.sym["SHIP"] + lab.sym["SH_TANK"]] = 1
    lab.poke("curx", 7)
    lab.poke("cury", 8)
    lab.poke("ldirty", 3)
    lab.until(lab.chart_ready, 120, "upgraded tank text")
    got2 = lab.text(lab.sym["KN_ROW"])
    r.append((got2 == as_seen("FUEL 20/30 DAY 1 HERE".ljust(24)), f"upgraded tank on chart: \"{got2}\""))
    st[lab.sym["SHIP"] + lab.sym["SH_TANK"]] = 0
    lab.poke("ldirty", 3)
    lab.until(lab.chart_ready, 120, "restored tank text")

    lab.look(7, 8)                       # the star and the worlds where QuPlace puts them:
    last = {}                            # the last RESP0 and RESP1 before the picture are its
    def spy(line, land, reg, val, pc):
        if reg == 0x05 and val != 6:     # the quadrant's kernel sets NUSIZ1: the picture starts
            last.setdefault("seen", dict(last))
        elif reg in (0x10, 0x11):
            last[reg] = pc
    lab.m.on_tia = spy
    lab.frames(2)
    lab.m.on_tia = None
    seen = last.get("seen", {})
    pos = lab.sym["PosObject"]
    r.append((seen.get(0x10) is not None and pos <= seen[0x10] < pos + 40 and seen.get(0x11) is not None
              and pos <= seen[0x11] < pos + 40,
              f"the star and the worlds placed by QuPlace, not the kit's text (RESP0 at ${seen.get(0x10, 0):04X}, RESP1 at ${seen.get(0x11, 0):04X})"))
    lab.back()

    lab.press("R")                       # the jump to I-9
    lab.press(fire=True)
    deep = set()
    for _ in range(400):
        lab.frame()
        if lab.z("room") == 1 and lab.z("clearing") == 0 and lab.z("phase") == 0:
            deep.add(masks(lab)[:3])
        if lab.z("room") == 1 and lab.z("phase") == 3 and lab.quad_ready():
            break
    lab.frames(3)
    r.append((deep == {(0, 0, False)}, f"deep space: no worlds, station or nebula {sorted(deep)}"))
    x, y = GAL.parse("I-9")
    r.append((masks(lab) == want_masks(gal[y][x]),
              f"after the jump to I-9: the picture {masks(lab)}, the model {want_masks(gal[y][x])}"))
    lab.back()
    bad = dots_ok(lab)
    r.append((not bad, "the dots after the jump" + ("; " + "; ".join(bad[:4]) if bad else "")))

    seen = {}                            # a look at one quadrant of each count, a station, a nebula
    for yy in range(16):
        for xx in range(16):
            q = gal[yy][xx]
            if q.blind:
                continue
            for key in (("n", len(q.worlds)), ("s", q.station), ("neb", q.nebula)):
                seen.setdefault(key, (xx, yy))
    for xx, yy in sorted(set(seen.values())):
        lab.look(xx, yy)
        lab.frames(3)
        q = gal[yy][xx]
        r.append((masks(lab) == want_masks(q),
                  f"a look at {GAL.code(xx, yy)}: the picture {masks(lab)}, the model {want_masks(q)}"))
        lab.back()

    for n in ("shipx", "curx"):          # the texts: from H-9 with fuel for one quadrant
        lab.poke(n, 7)
    for n in ("shipy", "cury"):
        lab.poke(n, 8)
    lab.poke("fuel", 1)
    lab.press("R")
    lab.press("R")
    lab.press(fire=True)
    lab.until(lambda: lab.z("ldirty") == 0, 120, "the refusal")
    got = lab.text(lab.sym["ST_ROW"])
    r.append((got == as_seen("NOT ENOUGH FUEL".ljust(24)), f"two away with fuel for one: \"{got}\""))
    for d in (999, 1000, 2047):
        lab.poke("day", d & 255)
        lab.poke("day", d >> 8, 1)
        lab.press("L" if d != 1000 else "R")
        lab.until(lambda: lab.z("ldirty") == 0, 120, "the day")
        got = lab.text(lab.sym["KN_ROW"])
        r.append((as_seen(f" DAY {d} ") in got, f"day {d}: \"{got}\""))

    lab.look(7, 8)                       # fire in the jump skips it
    lab.back()
    for n in ("fuel",):
        lab.poke(n, 20)
    lab.press("R")
    lab.press(fire=True)
    lab.until(lambda: lab.z("room") == 1 and lab.z("clearing") == 0, 120, "the jump")
    lab.frames(10)
    lab.press(fire=True)
    lab.frames(3)
    skipped = lab.z("phase") == 3 and lab.z("room") == 1
    lab.until(lab.quad_ready, 300, "the quadrant after the skip")
    q = gal[8][8]
    r.append((skipped and masks(lab) == want_masks(q) and lab.z("psize") == lab.z("tsize"),
              f"fire in deep space: the quadrant at once (phase {lab.z('phase')}, the picture {masks(lab)})"))
    lab.back()

    rows = []                            # the background stars: not all on one line
    with open(os.path.join(ROM_DIR, "build", "gen", "q_tables.inc")) as f:
        text = f.read().split("StarRow\n")[1].split("\n")[0]
        rows = text.replace(".byte", "").strip().split(",")
    r.append((len(set(rows)) > 2, f"the background stars' lines differ: {' '.join(rows)}"))

    lab.frames(60)
    lab.finish(r)
    report(r)


if __name__ == "__main__":
    main()
