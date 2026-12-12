"""Playing it: a jump, the return to the chart, and the chart after it.

    python3 tests/test_game.py          (make test)

From the start at H-9: the cursor one right, fire. The jump must play its
four phases (deep space, the flash, the arrival, cruising), the star must
grow to the quadrant's size, and the record must be the model's. Fire goes
back to the chart, which must draw again; SELECT rescans it. On every scan,
all 256 quadrants' dangers (kept for the chart's text) must be the model's
q.danger, written worlds and the blind spot included, and each quadrant's
colour what its overlay says by the model; the shift register must be where
it says. Every frame 262 lines throughout.
"""
from rig import GAL, GM, SEED, Rom, as_seen, compare, line1, report, rng, ship, ship_of, shows


def as_model(lab):
    """A model game where the ROM's ship is, on its day, its beacons lit, its
    hold as the ROM has it (no trades of its own)."""
    st = lab.m.e3ram[lab.sym["STATE"]]
    g = GM.Game(SEED)
    g.pos = (lab.z("shipx"), lab.z("shipy"))
    g.day = lab.z("day") + 256 * lab.z("day", 1)
    lit = st[lab.sym["LIT"]]
    g.lit = {GAL.parse(c) for i, (c, _, _) in enumerate(GAL.BEACONS) if lit >> i & 1}
    g.goods = list(st[lab.sym["SHIP"] + lab.sym["SH_GOODS"]:][:5])
    return g


def chart_ok(lab, gal):
    """Every quadrant's danger in RAM bank 3 against the model's q.danger,
    and every quadrant's colour in the chart's kernel (its store opcode in
    RAM banks 1 and 2) against what the overlay should show by the model:
    black uncharted; chart: in reach or not; danger: wild (2 or more) or not;
    news: fresh (game.Game.fresh) or not; market: pays well (game.Game.pays_well)
    or not.
    A list of what differs."""
    bad = []
    st = lab.m.e3ram[lab.sym["STATE"]]
    ovl, fuel = lab.z("ovl"), lab.z("fuel")
    ship = (lab.z("shipx"), lab.z("shipy"))
    g = as_model(lab)
    for q in range(256):
        x, y = q & 15, q >> 4
        m = gal[y][x]
        got = (st[lab.sym["DANGERS"] + (q >> 2)] >> (2 * (q & 3))) & 3
        if got != m.danger:
            bad.append(f"{GAL.code(x, y)} danger {got}, model {m.danger}")
        charted = st[lab.sym["CHARTED"] + (q >> 3)] & (0x80 >> (q & 7))
        if not charted:
            level = 0
        elif ovl == 1:
            level = 2 if m.danger >= 2 else 1
        elif ovl == 2:                   # the news: fresh or old, with the beacons lit in RAM
            level = 2 if g.fresh((x, y)) else 1
        elif ovl == 3:                   # the market: pays well, as heard
            level = 2 if g.pays_well((x, y)) else 1
        else:
            d = GAL.dist(ship, (x, y))
            level = 2 if (not m.blind and 0 < d <= 4 and d <= fuel) else 1
        bank = lab.m.e3ram[1 if y < 8 else 2]
        op = bank[lab.sym[f"CkBlk{y & 7}"] - 0xF000 + 2 * x]
        if op != [0x85, 0x86, 0x84][level]:
            bad.append(f"{GAL.code(x, y)} colour ${op:02X}, want level {level}")
    return bad


def main():
    lab = Rom()
    gal = GAL.galaxy(SEED)
    r = []
    lab.boot()
    got, want = ship(lab), ship_of(GM.Game(SEED), 0)
    r.append((got == want, f"the ship as it sets out: {got}" + ("" if got == want else f"; the model {want}")))
    bad = chart_ok(lab, gal)
    r.append((not bad, "after the deal: all 256 quadrants' danger and colour the model's" + ("; " + "; ".join(bad[:6]) if bad else "")))
    r.append((lab.z("regq") == 255 and lab.reg() == rng.quadrant_state(SEED, 255),
              f"the scan leaves the register at P-16 (regq {lab.z('regq')}, ${lab.reg():04X})"))

    lab.press("R")
    lab.until(lambda: lab.z("ldirty") == 0, 60, "the chart's text")
    want = as_seen("FUEL 20/20 DAY 1 J1".ljust(24))
    got = lab.text(lab.sym["KN_ROW"])
    r.append((got == want, f"the chart's second line, one right: \"{got}\""))

    lab.press(fire=True)                 # the jump to I-9
    phases, star = [], []
    for _ in range(400):
        lab.frame()
        if lab.z("room") == 1 and lab.z("clearing") == 0:
            p = lab.z("phase")
            if not phases or phases[-1][0] != p:
                phases.append([p, 0])
            phases[-1][1] += 1
            star.append(lab.z("psize"))
        if phases and phases[-1][0] == 3 and lab.quad_ready():
            break
    seq = [p for p, _ in phases]
    r.append((seq == [0, 1, 2, 3], f"the jump's phases {phases}"))
    flash = dict((p, k) for p, k in phases).get(1, 0)
    r.append((flash == lab.sym["FLASH_FRAMES"], f"the flash lasts {flash} frames"))
    x, y = GAL.parse("I-9")
    q = gal[y][x]
    tsize = [0, 1, 1, 2][q.star]
    r.append((lab.z("tsize") == tsize and lab.z("psize") == tsize and 3 in star,
              f"the star grows in: psize {lab.z('psize')}, the quadrant's size {tsize}"))
    bad = compare(lab.record(), q)
    r.append((not bad, "I-9: the record is the model's" + ("; " + "; ".join(bad) if bad else "")))
    got = lab.text(lab.sym["ST_ROW"])
    r.append((shows(got, line1(q)), f"I-9: \"{got}\""))
    r.append((lab.z("fuel") == 19 and lab.z("day") == 2, f"fuel {lab.z('fuel')}, day {lab.z('day')}"))

    lab.back()                           # fire: the chart again
    r.append((lab.z("shipx") == x and lab.z("shipy") == y, "back on the chart, the ship at I-9"))
    bad = chart_ok(lab, gal)
    r.append((not bad, "after the return: all 256 the model's" + ("; " + "; ".join(bad[:6]) if bad else "")))
    r.append((lab.reg() == rng.quadrant_state(SEED, lab.z("regq")),
              f"the register is at its quadrant (regq {lab.z('regq')})"))

    for k in range(2):                   # SELECT: danger, then the chart again
        lab.press(select=True)
        lab.until(lab.chart_ready, 600, "the rescan")
        bad = chart_ok(lab, gal)
        r.append((not bad and lab.reg() == rng.quadrant_state(SEED, lab.z("regq")),
                  f"rescan {k + 1} (overlay {lab.z('ovl')}): all 256 the model's, the register at its quadrant"
                  + ("; " + "; ".join(bad[:6]) if bad else "")))

    lab.press("L")                       # back to H-9, and look
    lab.press(fire=True)
    lab.until(lab.quad_ready, 400, "H-9")
    bad = compare(lab.record(), gal[8][7])
    r.append((not bad, "H-9 again: the record is the model's" + ("; " + "; ".join(bad) if bad else "")))
    lab.back()
    lab.frames(120)
    lab.finish(r)
    report(r)


if __name__ == "__main__":
    main()
