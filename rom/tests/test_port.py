"""M3: a world chosen, orbit, docking and the port, against the model.

    python3 tests/test_port.py          (make test)

From the start, docked at Tollgate: look at H-9, choose Tollgate, go into
orbit, read the two lines, choose LEAVE and come back with Tollgate still
chosen; dock, which is free since the ship is docked there already; leave
the port (the model's "leave"); go round again and dock, a day this time.
The ship's block and the day must be the model's game's after each step.

Then the port by the stick, as the model's port does it: every good's price
and whether it is bought or sold; buy medicine, two fewer than the most;
sell grain; refuel; repair; a shield at a yard (the yard poked in, the model
told straight); leave. The lines, the ship and the fuel after each.

Last, Halcyon Yard (F-6), the ship put there: dock, a day; the drive and
the scanner, sold only there; leave, and the chart's range is the new
drive's.
"""
from rig import GAL, GM, SEED, SHIP_FIELDS, Rom, as_seen, report, ship, ship_of
from model import market as M
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "tools"))
import port_pic as PP                    # noqa: E402

ROOM_QUAD, ROOM_ORBIT, ROOM_PORT = 1, 2, 3
PI_FUEL, PI_REPAIR, PI_SHIELD, PI_DRIVE, PI_SCANNER, PI_JOB, PI_LEAVE = 5, 6, 9, 11, 12, 13, 17
PI_HUB_EXCH, PI_HUB_SERV, PI_HUB_BAR, PI_RUMOUR, PI_TALK, PI_BACK = 18, 19, 20, 21, 22, 23


def ready(lab, room):
    return lab.z("room") == room and lab.z("clearing") == 0 and lab.z("qldirty") == 0 \
        and (room != ROOM_QUAD or lab.z("qstep") == 0)


def main():
    lab = Rom()
    gal = GAL.galaxy(SEED)
    g = GM.Game(SEED)
    home = g.docked
    r = []
    lab.boot()
    lab.press(fire=True)                 # look at H-9
    lab.until(lambda: ready(lab, ROOM_QUAD), 300, "H-9")
    q = gal[8][7]
    got = lab.text(lab.sym["KN_ROW"])
    r.append((got == as_seen(f"> {home.name} CAP 7 D0".ljust(24)), f"the quadrant offers Tollgate: \"{got}\""))

    lab.press(fire=True)                 # orbit
    lab.until(lambda: ready(lab, ROOM_ORBIT), 300, "orbit")
    l1, l2 = lab.text(lab.sym["ST_ROW"]), lab.text(lab.sym["KN_ROW"])
    r.append((l1 == as_seen("ORBIT TOLLGATE CAP 7".ljust(24)) and l2 == as_seen(">DOCK   LEAVE   SCAN".ljust(24)),
              f"in orbit: \"{l1}\" / \"{l2}\""))
    r.append((lab.z("day") == 1, f"orbit costs nothing: day {lab.z('day')}"))

    lab.press("R")                       # LEAVE: back, Tollgate still chosen
    l2 = lab.text(lab.sym["KN_ROW"])
    lab.press(fire=True)
    lab.until(lambda: ready(lab, ROOM_QUAD), 300, "the quadrant again")
    r.append((l2 == as_seen(" DOCK  >LEAVE   SCAN".ljust(24)) and lab.z("qsel") == 0,
              f"LEAVE: \"{l2}\", then the quadrant with qsel {lab.z('qsel')}"))

    lab.press(fire=True)                 # orbit, and dock: docked here already, so free
    lab.until(lambda: ready(lab, ROOM_ORBIT), 300, "orbit")
    lab.press(fire=True)
    lab.until(lambda: ready(lab, ROOM_PORT), 300, "the port")
    want = ship_of(g, 0)
    r.append((ship(lab) == want and lab.z("day") == g.day, f"docked at Tollgate, already there: day {lab.z('day')}, the model's {g.day}"))

    lab.until(lambda: lab.z("pstep") == 6 and lab.z("ppic") == 12 and lab.z("qldirty") == 0, 300, "the port's prices")
    lab.press("L")                       # leave the port: left from EXCHANGE is LAUNCH
    lab.until(lambda: lab.z("qldirty") == 0, 300, "the port")
    r.append((lab.text(lab.sym["KN_ROW"]) == as_seen("> LAUNCH".ljust(24)), "left of the first item, LAUNCH"))
    lab.press(fire=True)
    g.act(("leave",))
    lab.until(lambda: ready(lab, ROOM_QUAD), 300, "the quadrant after the port")
    r.append((ship(lab) == ship_of(g, 0xFF), f"left the port: dock ${ship(lab)['dock']:02X}"))

    lab.press(fire=True)                 # round again, and dock: a day
    lab.until(lambda: ready(lab, ROOM_ORBIT), 300, "orbit")
    lab.press(fire=True)
    lab.until(lambda: ready(lab, ROOM_PORT), 300, "the port")
    g.act(("dock", home))
    r.append((ship(lab) == ship_of(g, 0) and lab.z("day") == g.day,
              f"docked again: day {lab.z('day')}, the model's {g.day}"))
    port(lab, g, r)
    halcyon(lab, g, r)
    lab.frames(30)
    lab.finish(r)
    report(r)


VERB = {True: "BUY", False: "SELL"}


def poke_ship(lab, field, v):
    lab.m.e3ram[lab.sym["STATE"]][lab.sym["SHIP"] + SHIP_FIELDS.index(field)] = v


class Port:
    """The port's lines, waiting, stepping and comparing, for lab and g."""

    def __init__(self, lab, g, r):
        self.lab, self.g, self.r = lab, g, r

    def lines(self):
        return self.lab.text(self.lab.sym["ST_ROW"]), self.lab.text(self.lab.sym["KN_ROW"])

    def ready(self):
        z = self.lab.z
        return z("room") == ROOM_PORT and z("clearing") == 0 and z("qldirty") == 0 and z("pstep") == 6 and z("ppic") == 12

    def _place_of(self, item):
        if item < PI_FUEL:
            return 1
        if item < PI_JOB:
            return 2
        if item in (PI_JOB, PI_JOB + 1, PI_JOB + 2, PI_JOB + 3, PI_RUMOUR, PI_TALK):
            return 3
        return 0

    def _step_to(self, item):
        for _ in range(18):
            if self.lab.z("pitem") == item:
                return
            self.lab.press("R")
            self.lab.until(self.ready, 300, "the port")
        raise AssertionError(f"no item {item} in place {self.lab.z('pplace')}")

    def go(self, item):
        want_place = self._place_of(item)
        if self.lab.z("pplace") != want_place:
            if self.lab.z("pplace") != 0:
                self._step_to(PI_BACK)
                self.lab.press(fire=True)
                self.lab.until(self.ready, 300, "back to concourse")
            if want_place != 0:
                self._step_to(PI_LEAVE + want_place)
                self.lab.press(fire=True)
                self.lab.until(self.ready, 300, f"enter place {want_place}")
        self._step_to(item)

    def do(self):
        """Fire on the item, and fire on the amount as it starts."""
        self.lab.press(fire=True)
        self.lab.until(self.ready, 300, "the amount")
        self.lab.press(fire=True)
        self.lab.until(self.ready, 300, "the port")

    def same(self, what):
        g, lab = self.g, self.lab
        got = ship(lab)
        state = f"CR {g.credit} H {g.hold_used()}/{g.hold_max()} F {g.fuel}/{g.fuel_max()}"
        ok = got == ship_of(g, 0) and lab.z("fuel") == g.fuel and self.lines()[0] == as_seen(state.ljust(24))
        self.r.append((ok, f"{what}: \"{self.lines()[0]}\"" + ("" if ok else f", ship {got}, the model's {ship_of(g, 0)}")))


def port(lab, g, r):
    w = g.docked
    p = Port(lab, g, r)
    lines, ready, go, same = p.lines, p.ready, p.go, p.same

    lab.until(ready, 300, "the port's prices")    # the concourse picture, every dot, and the Concord beacon
    dock_lit, (lc, lt, lb, lr) = PP.pic_dock()
    dock_light = {(x, y) for y in range(lt, lt + lr)
                  for x in range(lc * 8, lc * 8 + 8) if lb & (0x80 >> (x % 8))}
    seen = set()
    for _ in range(40):
        got = {(x, y) for x, y in lab.picture() if y < 64}
        on = bool(lab.z("frame") & 16)
        want = dock_lit | (dock_light if on else set())
        if got != want:
            r.append((False, f"the port's picture: {len(got ^ want)} dots wrong, the beacon {'lit' if on else 'out'}"))
            break
        seen.add(on)
        lab.frames(1)
    else:
        r.append((seen == {True, False}, "the port's picture, every dot, and its beacon lit and out"))

    g.credit = 3000                      # enough for everything below, in both
    poke_ship(lab, "credit", 3000 & 0xFF)
    poke_ship(lab, "credit_hi", 3000 >> 8)
    lab.until(ready, 300, "the port's prices")
    seen, bad = 0, []
    for gd in range(M.N_GOODS):
        sells, buys = M.trades(w, gd)
        if not (sells or buys):
            continue
        go(gd)
        want = f"> {VERB[sells]} {M.GOODS[gd]} CR {g.price(w, gd)}"
        seen += 1
        if lines()[1] != as_seen(want.ljust(24)):
            bad.append(f"\"{lines()[1]}\" for \"{want}\"")
    r.append((not bad and seen >= 3, f"{seen} goods, priced and bought or sold as the model has them"
              + ("; " + "; ".join(bad) if bad else "")))

    sold = [gd for gd in range(M.N_GOODS) if M.trades(w, gd)[0]]       # what the Exchange opens on
    bought = [gd for gd in range(M.N_GOODS) if M.trades(w, gd)[1]]
    opened = []
    for held in [[]] + [[gd] for gd in range(M.N_GOODS)] + [bought[-1:] + sold[:1]]:
        for gd in range(M.N_GOODS):
            poke_ship(lab, f"g{gd}", 3 if gd in held else 0)
        go(PI_LEAVE + 1)
        lab.press(fire=True)
        lab.until(ready, 300, "the Exchange")
        want = ([gd for gd in held if gd in bought] or sold)[0]
        opened.append((held, lab.z("pitem"), want))
    for gd in range(M.N_GOODS):
        poke_ship(lab, f"g{gd}", g.goods[gd])
    r.append((bool(sold and bought) and all(a == b for _, a, b in opened),
              f"the Exchange opens on a good held that sells here, or on one to buy: {opened}"))

    med = M.MEDICINE                     # buy medicine: from the most, two fewer
    go(med)
    lab.press(fire=True)
    lab.until(ready, 300, "the amount")
    n = g.can_buy(med)
    want = f"BUY {n} MEDICINE CR {g.cost(med, n)}"
    r.append((lines()[0] == as_seen(want.ljust(24)), f"the amount starts at the most: \"{lines()[0]}\""))
    for _ in range(2):
        lab.press("D")
        lab.until(ready, 300, "the amount")
    want = f"BUY {n - 2} MEDICINE CR {g.cost(med, n - 2)}"
    r.append((lines()[0] == as_seen(want.ljust(24)), f"two fewer: \"{lines()[0]}\""))
    lab.press(fire=True)
    g.act(("buy", med, n - 2))
    lab.until(ready, 300, "the port after buying")
    same(f"bought {n - 2} medicine")
    want = f"> BUY MEDICINE CR {g.price(w, med)}"
    r.append((lines()[1] == as_seen(want.ljust(24)), f"its price moved: \"{lines()[1]}\", the model's {g.price(w, med)}"))

    poke_ship(lab, "g0", 6)              # sell grain: all of it
    g.goods[M.GRAIN] = 6
    go(M.GRAIN)
    lab.press(fire=True)
    lab.until(ready, 300, "the amount")
    want = f"SELL 6 GRAIN CR {M.trade(g.seed, w, M.GRAIN, 6, g.day, g.impacts)}"
    r.append((lines()[0] == as_seen(want.ljust(24)), f"selling all: \"{lines()[0]}\", want \"{want}\""))
    lab.press(fire=True)
    g.act(("sell", M.GRAIN, 6))
    lab.until(ready, 300, "the port after selling")
    same("sold 6 grain")

    lab.poke("fuel", 12)                 # refuel
    g.fuel = 12
    go(PI_FUEL)
    lab.press(fire=True)
    lab.until(ready, 300, "the amount")
    n = [a for a in g.port_actions() if a[0] == "refuel"][0][1]
    lab.press(fire=True)
    g.act(("refuel", n))
    lab.until(ready, 300, "the port after refuelling")
    same(f"refuelled {n}")

    poke_ship(lab, "hull", 15)           # repair
    g.hull = 15
    go(PI_REPAIR)
    lab.press(fire=True)
    lab.until(ready, 300, "the amount")
    lab.press(fire=True)
    g.act(("repair", 5))
    lab.until(ready, 300, "the port after repairs")
    same("repaired 5")

    lab.poke("pyard", 1)                 # a shield, as at a yard
    go(PI_SHIELD)
    want = f"> BUY SHIELD CR {g.upgrade_cost('shield')}"
    r.append((lines()[1] == as_seen(want.ljust(24)), f"at a yard: \"{lines()[1]}\""))
    lab.press(fire=True)
    lab.until(ready, 300, "the amount")
    lab.press(fire=True)
    g._port(("upgrade", "shield"))
    lab.until(ready, 300, "the port after the yard")
    same("a shield fitted")

    poke_ship(lab, "hold", 1)            # the slowest: 30 units, sold
    poke_ship(lab, "g4", 30)
    g.up["hold"], g.goods[M.LUXURIES] = 1, 30
    go(M.LUXURIES)
    lab.press(fire=True)
    lab.until(ready, 300, "the amount")
    lab.press(fire=True)
    g.act(("sell", M.LUXURIES, 30))
    lab.until(ready, 300, "the port after selling")
    same("sold 30 luxuries")

    lab.press("L")                       # leave: from the first item, back round
    go(PI_LEAVE)
    lab.press(fire=True)
    g.act(("leave",))
    lab.until(lambda: lab.z("room") == ROOM_QUAD and lab.z("clearing") == 0, 300, "the quadrant")
    r.append((ship(lab) == ship_of(g, 0xFF), "left the port, the ship the model's"))


def halcyon(lab, g, r):
    lab.back()
    r.append((lab.z("crange1") == GM.DRIVE_RANGE[0] + 1, f"the chart's range, the first drive's: {lab.z('crange1') - 1}"))
    w = GAL.written_world(SEED, "HALCYON YARD")
    lab.look(*w.pos)                     # the ship put at F-6, as the model's
    g.pos = w.pos
    lab.press(fire=True)                 # orbit Halcyon Yard, and dock: a day
    lab.until(lambda: ready(lab, ROOM_ORBIT), 300, "orbit")
    lab.press(fire=True)
    g.act(("dock", w))
    p = Port(lab, g, r)
    lab.until(p.ready, 300, "Halcyon Yard's port")
    r.append((lab.z("day") == g.day, f"docked at Halcyon Yard: day {lab.z('day')}, the model's {g.day}"))
    for item, what in ((PI_DRIVE, "drive"), (PI_SCANNER, "scanner")):
        p.go(item)
        want = f"> BUY {what.upper()} CR {g.upgrade_cost(what)}"
        r.append((p.lines()[1] == as_seen(want.ljust(24)), f"Halcyon Yard sells the {what}: \"{p.lines()[1]}\""))
        p.do()
        g.act(("upgrade", what))
        p.same(f"the {what} fitted")
    # Scanner is now maxed (1/1): verify it is hidden from the port item cycle
    seen_items = set()
    for _ in range(20):
        seen_items.add(lab.z("pitem"))
        lab.press("R")
        lab.until(p.ready, 300, "item cycle")
    r.append((PI_SCANNER not in seen_items and PI_DRIVE in seen_items,
              f"maxed scanner hidden, drive (1/2) still listed"))
    # With low credits (100), drive (1800) should read "> DRIVE CR 1800 NO CR" and show NOT ENOUGH CREDITS on fire
    saved_cr = g.credit
    poke_ship(lab, "credit", 100)
    poke_ship(lab, "credit_hi", 0)
    p.go(PI_DRIVE)
    lab.poke("qldirty", 3)
    lab.until(p.ready, 300, "redraw low credits")
    want_low = f"> DRIVE CR {g.upgrade_cost('drive')} NO CR"
    r.append((p.lines()[1] == as_seen(want_low.ljust(24)), f"unaffordable drive line: \"{p.lines()[1]}\""))
    lab.press(fire=True)
    lab.until(p.ready, 300, "unaffordable confirm")
    r.append((p.lines()[1] == as_seen("NOT ENOUGH CREDITS".ljust(24)),
              f"unaffordable fire cue: \"{p.lines()[1]}\""))
    lab.press("L")
    lab.until(p.ready, 300, "back from unaffordable")
    poke_ship(lab, "credit", saved_cr & 0xFF)
    poke_ship(lab, "credit_hi", saved_cr >> 8)
    p.go(PI_LEAVE)
    lab.press(fire=True)
    g.act(("leave",))
    lab.until(lambda: ready(lab, ROOM_QUAD), 300, "the quadrant")
    lab.back()
    r.append((lab.z("crange1") == GM.DRIVE_RANGE[1] + 1, f"the chart's range, the new drive's: {lab.z('crange1') - 1}"))
    # Low Harbour (B-3) is now a Drift yard selling drives and scanners too
    lh = GAL.written_world(SEED, "LOW HARBOUR")
    lab.look(*lh.pos)
    g.pos = lh.pos
    lab.press(fire=True)
    lab.until(lambda: ready(lab, ROOM_ORBIT), 300, "orbit Low Harbour")
    r.append((lab.z("omotion") == 2, f"Low Harbour orbit motion {lab.z('omotion')} (want 2 pulsing yard)"))
    lab.press(fire=True)
    g.act(("dock", lh))
    p = Port(lab, g, r)
    lab.until(p.ready, 300, "Low Harbour port")
    r.append((lab.z("pyard") == 3, f"Low Harbour pyard {lab.z('pyard')} (want 3: yard + drives)"))
    p.go(PI_DRIVE)
    want_lh = f"> BUY DRIVE CR {g.upgrade_cost('drive')}"
    r.append((p.lines()[1] == as_seen(want_lh.ljust(24)), f"Low Harbour sells drive: \"{p.lines()[1]}\""))
    p.go(PI_LEAVE)
    lab.press(fire=True)
    g.act(("leave",))
    lab.until(lambda: ready(lab, ROOM_QUAD), 300, "quadrant after Low Harbour")
    lab.back()
    orbit_anims(lab, r)


def orbit_anims(lab, r):
    """M3: verify pulsing light, orbiting moon (with occlusion), drift, and still in orbit."""
    # Pulsing light at Tollgate (H-9, capital)
    w = GAL.written_world(SEED, "TOLLGATE")
    lab.look(*w.pos)
    lab.press(fire=True)
    lab.until(lambda: ready(lab, ROOM_ORBIT), 300, "orbit Tollgate")
    ys, cols = set(), set()
    for _ in range(130):
        lab.frames(1)
        y = lab.z("oobjy")
        ys.add(y)
        if y != 0x80:
            cols.add(lab.z("oobjcol"))
    r.append((lab.z("omotion") == 2 and 0x80 in ys and len(ys) == 2 and len(cols) >= 4,
              f"Tollgate pulsing light: motion {lab.z('omotion')}, ys {sorted(ys)}, {len(cols)} luminances"))
    lab.press("R")
    lab.press(fire=True)
    lab.until(lambda: ready(lab, ROOM_QUAD), 300, "leave Tollgate orbit")
    lab.back()

    # Orbiting moon at Kestrel Station (E-10, outpost)
    w = GAL.written_world(SEED, "KESTREL STATION")
    lab.look(*w.pos)
    lab.press(fire=True)
    lab.until(lambda: ready(lab, ROOM_ORBIT), 300, "orbit Kestrel")
    ys, xs = set(), set()
    for _ in range(140):
        lab.frames(1)
        ys.add(lab.z("oobjy"))
        xs.add(lab.z("oobjx"))
    r.append((lab.z("omotion") == 3 and 0x80 in ys and 58 in ys and 52 in ys and min(xs) <= 25 and max(xs) >= 130,
              f"Kestrel moon: motion {lab.z('omotion')}, ys {sorted(ys)}, x {min(xs)}..{max(xs)}"))
    lab.press("R")
    lab.press(fire=True)
    lab.until(lambda: ready(lab, ROOM_QUAD), 300, "leave Kestrel orbit")
    lab.back()

    # Drifting bands at Brightwater (K-11, farm)
    w = GAL.written_world(SEED, "BRIGHTWATER")
    lab.look(*w.pos)
    lab.press(fire=True)
    lab.until(lambda: ready(lab, ROOM_ORBIT), 300, "orbit Brightwater")
    d0 = lab.z("odrift")
    lab.frames(40)
    r.append((lab.z("omotion") == 1 and lab.z("odrift") != d0 and lab.z("oobjy") == 0x80,
              f"Brightwater drift: motion {lab.z('omotion')}, drift {d0}->{lab.z('odrift')}"))
    lab.press("R")
    lab.press(fire=True)
    lab.until(lambda: ready(lab, ROOM_QUAD), 300, "leave Brightwater orbit")
    lab.back()

    # Still world at Ninefold (I-4, mine)
    w = GAL.written_world(SEED, "NINEFOLD")
    lab.look(*w.pos)
    lab.press(fire=True)
    lab.until(lambda: ready(lab, ROOM_ORBIT), 300, "orbit Ninefold")
    lab.frames(40)
    r.append((lab.z("omotion") == 0 and lab.z("odrift") == 0 and lab.z("oobjy") == 0x80,
              f"Ninefold still: motion {lab.z('omotion')}, drift {lab.z('odrift')}, y ${lab.z('oobjy'):02X}"))
    lab.press("R")
    lab.press(fire=True)
    lab.until(lambda: ready(lab, ROOM_QUAD), 300, "leave Ninefold orbit")
    lab.back()


if __name__ == "__main__":
    main()
