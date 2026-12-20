"""The news in the ROM against the model.

    python3 tests/test_news.py          (make test)

How old the news of each quadrant is (game.Game.delay): GalDelay, the scan's
copy, and NwDelay, the chart text's, are called straight from the test for
all 256 quadrants, with the ship in several places and with the beacons
lit as at the start, with Lantern Reach lit, and with every beacon lit.
Each must be the model's, in the time the scan gives it.

Then on the chart: SELECT steps to the news overlay, and every quadrant's
colour must be the model's (bright if game.Game.fresh), and the first line
under the cursor must say how old the news there is, as the model has it;
all with every frame 262 lines.

Then the market overlay, with goods in the hold and on a later day: every
quadrant's best price as heard in RAM bank 3 (MKP, MKG) must be the model's
(game.Game.heard_market), its colour bright where it pays well, and the line
under the cursor the good and the price; and with the hold empty, every
quadrant dim and the line HOLD EMPTY.
"""
import random

from rig import GAL, GM, SEED, Rom, as_seen, call, report
from test_game import as_model, chart_ok
from model import market as M

DELAY_CYCLES = 700                       # the most a delay may take (the news scans a quadrant a unit)


def main():
    lab = Rom()
    lab.boot()
    r = []
    st = lab.m.e3ram[lab.sym["STATE"]]
    g = GM.Game(SEED)
    beacons = [GAL.parse(c) for c, _, _ in GAL.BEACONS]
    lits = [(0x0F, "the Concord's four"), (0x1F, "and Lantern Reach"), (0x3F, "all six")]
    rnd = random.Random(4)
    ships = [g.pos, (0, 0), (15, 15), (11, 5), (3, 12)] + [(rnd.randrange(16), rnd.randrange(16)) for _ in range(3)]
    for label, sl in (("GalDelay", "SL_RULES"), ("NwDelay", "SL_CHTEXT")):
        bad, most, n = [], 0, 0
        for bits, what in lits:
            st[lab.sym["LIT"]] = bits
            g.lit = {b for i, b in enumerate(beacons) if bits >> i & 1}
            for sx, sy in ships:
                lab.poke("shipx", sx)
                lab.poke("shipy", sy)
                g.pos = (sx, sy)
                for q in range(256):
                    c = call(lab, label, lab.sym[sl], a=q)
                    most = max(most, c)
                    got, want = lab.regs[0], g.delay((q & 15, q >> 4)) & 0xFF
                    n += 1
                    if got != want and len(bad) < 3:
                        bad.append(f"{what}, ship {GAL.code(sx, sy)}: {GAL.code(q & 15, q >> 4)} {got}, the model's {want}")
        r.append((not bad, f"{label}: {n} quadrants' news is as old as the model's" + ("" if not bad else ": " + "; ".join(bad))))
        r.append((most <= DELAY_CYCLES, f"{label} takes at most {most} cycles, of {DELAY_CYCLES}"))
    chart(r)
    market(r)
    report(r)


def age_text(d):
    return "1 DAY AHEAD" if d < 0 else "TODAY" if d == 0 else f"{d} DAY OLD" if d == 1 else f"{d} DAYS OLD"


def chart(r):
    lab = Rom()
    lab.boot()
    gal = GAL.galaxy(SEED)
    g = GM.Game(SEED)
    lab.press(select=True)
    lab.until(lab.chart_ready, 600, "the danger overlay")
    lab.press(select=True)
    lab.until(lab.chart_ready, 900, "the news overlay")
    bad = chart_ok(lab, gal)
    r.append((lab.z("ovl") == 2 and not bad, f"the news overlay: all 256 quadrants' colour the model's"
              + ("; " + "; ".join(bad[:4]) if bad else "")))
    fresh = sum(g.fresh((x, y)) and (x, y) in g.charted for y in range(16) for x in range(16))
    lines, wrong = 0, []
    for stick in ["R", "R", "R", "U", "U", "L", "D", "D", "D", "D", "D"]:
        lab.press(stick)
        lab.until(lab.chart_ready, 120, "the line")
        x, y = lab.z("curx"), lab.z("cury")
        code = GAL.code(x, y)
        if (x, y) in g.charted:
            want = f"NEWS {code} {age_text(g.delay((x, y)))}"
        else:
            want = f"NEWS {code} UNCHARTED"
        got = lab.text(lab.sym["ST_ROW"])
        lines += 1
        if got != as_seen(want.ljust(24)):
            wrong.append(f"\"{got}\", want \"{want}\"")
    r.append((not wrong, f"the line under the cursor, {lines} places: how old the news is ({fresh} fresh at the start)"
              + ("; " + "; ".join(wrong[:3]) if wrong else "")))
    # Light Lantern Reach (bit 4) and chart L-6: verify 1 DAY AHEAD text & bright colour
    st = lab.m.e3ram[lab.sym["STATE"]]
    st[lab.sym["LIT"]] = 0x1F
    lx, ly = GAL.LANTERN_POS
    lq = ly * 16 + lx
    st[lab.sym["CHARTED"] + (lq >> 3)] |= 0x80 >> (lq & 7)
    lab.poke("curx", lx)
    lab.poke("cury", ly)
    lab.poke("scanrow", 0)
    lab.poke("scol", 0)
    lab.poke("scan", 1)
    lab.poke("ldirty", 3)
    lab.until(lab.chart_ready, 900, "Lantern Reach lit news overlay")
    got_lr = lab.text(lab.sym["ST_ROW"])
    bad_lr = chart_ok(lab, gal)
    r.append((got_lr == as_seen("NEWS L-6 1 DAY AHEAD".ljust(24)) and not bad_lr,
              f"Lantern Reach lit: \"{got_lr}\", overlay matches model ({len(bad_lr)} bad)"))
    lab.finish(r)



def to_market(lab):
    """SELECT to the market overlay, and on until all is heard and shown.
    Returns (frames_taken, saw_scanning_cue)."""
    while lab.z("ovl") != 3:
        lab.press(select=True)
        lab.until(lab.chart_ready, 900, "the next overlay")
    n = lab.n
    saw_scan = lab.text(lab.sym["ST_ROW"]) == as_seen("MARKET H-9 SCANNING".ljust(24))
    lab.until(lambda: lab.z("nwi", 1) & 0x80 and lab.chart_ready(), 3000, "the market heard")
    return lab.n - n, saw_scan


def market_text(g, x, y, charted):
    code = GAL.code(x, y)
    if (x, y) not in charted:
        return f"MARKET {code} UNCHARTED"
    if not any(g.goods):
        return f"MARKET {code} HOLD EMPTY"
    h = g.heard_market((x, y))
    if h is None:
        return f"MARKET {code} NO BUYER"
    return f"MARKET {code} {M.GOODS[h[1]]} {h[2]}"


def market(r):
    for day, hold in ((57, [3, 0, 2, 0, 1]), (300, [0, 4, 0, 0, 0]), (9, [0, 0, 0, 0, 0])):
        lab = Rom()
        lab.boot()
        st = lab.m.e3ram[lab.sym["STATE"]]
        if not any(hold):
            # Seed stale MKP values to prove the empty-hold fast path clears them
            for q in range(256):
                st[lab.sym["MKP"] + q] = 200
        for i, n in enumerate(hold):
            st[lab.sym["SHIP"] + lab.sym["SH_GOODS"] + i] = n
        lab.poke("day", day & 0xFF)
        lab.poke("day", day >> 8, 1)
        frames, saw_scan = to_market(lab)
        if any(hold):
            r.append((saw_scan, f"day {day}: shows SCANNING while market scan runs"))
        else:
            r.append((frames <= 3 and not saw_scan,
                      f"day {day}: empty hold skips scan cleanly ({frames} frames)"))
        g = as_model(lab)
        charted = {(q & 15, q >> 4) for q in range(256)
                   if st[lab.sym["CHARTED"] + (q >> 3)] & (0x80 >> (q & 7))}
        bad, bright = [], 0
        for (x, y) in sorted(charted):
            q = y * 16 + x
            got = st[lab.sym["MKP"] + q]
            gd = st[lab.sym["MKG"] + (q >> 1)] >> (4 * (q & 1)) & 15
            h = g.heard_market((x, y))
            want = 0 if h is None else h[0] + 128
            if got != want or (h and gd != h[1]):
                bad.append(f"{GAL.code(x, y)} {got - 128 if got else None}/{gd}, the model's {h}")
            bright += g.pays_well((x, y))
        what = f"day {day}, hold {hold}"
        r.append((not bad, f"{what}: {len(charted)} charted quadrants' best price as heard the model's, "
                  f"in {frames} frames" + ("; " + "; ".join(bad[:3]) if bad else "")))
        bad = chart_ok(lab, GAL.galaxy(SEED))
        r.append((not bad, f"{what}: the market overlay's colours the model's ({bright} pay well)"
                  + ("; " + "; ".join(bad[:4]) if bad else "")))
        wrong = []
        places = [(x, y) for (x, y) in sorted(charted) if g.heard_market((x, y))][:3] + [(0, 0), (lab.z("shipx"), lab.z("shipy"))]
        for x, y in places:
            lab.poke("curx", x)
            lab.poke("cury", y)
            lab.poke("ldirty", lab.z("ldirty") | 1)
            lab.until(lab.chart_ready, 120, "the line")
            want = market_text(g, x, y, charted)
            got = lab.text(lab.sym["ST_ROW"])
            if got != as_seen(want.ljust(24)):
                wrong.append(f"\"{got}\", want \"{want}\"")
        r.append((not wrong, f"{what}: the line under the cursor in {len(places)} places"
                  + ("; " + "; ".join(wrong[:3]) if wrong else "")))
        lab.finish(r)


if __name__ == "__main__":
    main()
