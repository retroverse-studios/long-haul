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
"""
from rig import GAL, GM, SEED, SHIP_FIELDS, Rom, as_seen, report, ship, ship_of
from model import market as M

ROOM_QUAD, ROOM_ORBIT, ROOM_PORT = 1, 2, 3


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
    r.append((l1 == as_seen("ORBIT TOLLGATE CAP 7".ljust(24)) and l2 == as_seen(">DOCK   LEAVE".ljust(24)),
              f"in orbit: \"{l1}\" / \"{l2}\""))
    r.append((lab.z("day") == 1, f"orbit costs nothing: day {lab.z('day')}"))

    lab.press("R")                       # LEAVE: back, Tollgate still chosen
    l2 = lab.text(lab.sym["KN_ROW"])
    lab.press(fire=True)
    lab.until(lambda: ready(lab, ROOM_QUAD), 300, "the quadrant again")
    r.append((l2 == as_seen(" DOCK  >LEAVE".ljust(24)) and lab.z("qsel") == 0,
              f"LEAVE: \"{l2}\", then the quadrant with qsel {lab.z('qsel')}"))

    lab.press(fire=True)                 # orbit, and dock: docked here already, so free
    lab.until(lambda: ready(lab, ROOM_ORBIT), 300, "orbit")
    lab.press(fire=True)
    lab.until(lambda: ready(lab, ROOM_PORT), 300, "the port")
    want = ship_of(g, 0)
    r.append((ship(lab) == want and lab.z("day") == g.day, f"docked at Tollgate, already there: day {lab.z('day')}, the model's {g.day}"))

    lab.until(lambda: lab.z("pstep") == 5 and lab.z("qldirty") == 0, 300, "the port's prices")
    lab.press("L")                       # leave the port: left from the first item is LEAVE
    lab.until(lambda: lab.z("qldirty") == 0, 300, "the port")
    r.append((lab.text(lab.sym["KN_ROW"]) == as_seen("> LEAVE".ljust(24)), "left of the first item, LEAVE"))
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
    lab.frames(30)
    lab.finish(r)
    report(r)


VERB = {True: "BUY", False: "SELL"}
NAMES = M.GOODS + ["FUEL", "REPAIR", "TANK", "HOLD", "SHIELD", "GUN", "LEAVE"]


def poke_ship(lab, field, v):
    lab.m.e3ram[lab.sym["STATE"]][lab.sym["SHIP"] + SHIP_FIELDS.index(field)] = v


def port(lab, g, r):
    w = g.docked
    lines = lambda: (lab.text(lab.sym["ST_ROW"]), lab.text(lab.sym["KN_ROW"]))
    ready = lambda: lab.z("room") == ROOM_PORT and lab.z("clearing") == 0 \
        and lab.z("qldirty") == 0 and lab.z("pstep") == 5

    def go(item):
        for _ in range(12):
            if lab.z("pitem") == item:
                return
            lab.press("R")
            lab.until(ready, 300, "the port")
        raise AssertionError(f"no item {item}")

    def state():
        return f"CR {g.credit} H {g.hold_used()}/{g.hold_max()} F {g.fuel}/{g.fuel_max()}"

    def same(what):
        got = ship(lab)
        ok = got == ship_of(g, 0) and lab.z("fuel") == g.fuel and lines()[0] == as_seen(state().ljust(24))
        r.append((ok, f"{what}: \"{lines()[0]}\"" + ("" if ok else f", ship {got}, the model's {ship_of(g, 0)}")))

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
    r.append((lines()[0] == as_seen(want.ljust(24)), f"selling all: \"{lines()[0]}\""))
    lab.press(fire=True)
    g.act(("sell", M.GRAIN, 6))
    lab.until(ready, 300, "the port after selling")
    same("sold 6 grain")

    lab.poke("fuel", 12)                 # refuel
    g.fuel = 12
    go(5)
    lab.press(fire=True)
    lab.until(ready, 300, "the amount")
    n = [a for a in g.port_actions() if a[0] == "refuel"][0][1]
    lab.press(fire=True)
    g.act(("refuel", n))
    lab.until(ready, 300, "the port after refuelling")
    same(f"refuelled {n}")

    poke_ship(lab, "hull", 15)           # repair
    g.hull = 15
    go(6)
    lab.press(fire=True)
    lab.until(ready, 300, "the amount")
    lab.press(fire=True)
    g.act(("repair", 5))
    lab.until(ready, 300, "the port after repairs")
    same("repaired 5")

    lab.poke("pyard", 1)                 # a shield, as at a yard
    go(9)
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
    go(11)
    lab.press(fire=True)
    g.act(("leave",))
    lab.until(lambda: lab.z("room") == ROOM_QUAD and lab.z("clearing") == 0, 300, "the quadrant")
    r.append((ship(lab) == ship_of(g, 0xFF), "left the port, the ship the model's"))


if __name__ == "__main__":
    main()
