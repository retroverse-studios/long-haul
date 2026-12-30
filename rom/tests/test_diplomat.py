"""The strategy guide's Drift Diplomat, flown on the cartridge by the stick.

    python3 tests/test_diplomat.py          the first 40 days (make test)
    python3 tests/test_diplomat.py 200      the whole voyage

model/diplomat.py plays the voyage by the rules, with its own copy of the
cartridge's bars. Here every step of it is pressed on the stick, and after
each the cartridge's ship must be the model's: the credits, the hold, the
standing with both powers, the experience and the coin.
"""
import sys

from rig import GAL, GM, ROOM_CARD, SEED, Rom, report, ship, ship_of
from model import diplomat as D
import test_port as TP

ITEM = {"tank": 7, "hold": 8, "shield": 9, "gun": 10, "drive": 11, "scanner": 12}
CARD = {D.STANDOFF: 6, D.MARSHAL: 7, D.WAGER: 8, D.SALVAGER: 9}


class Flight:
    def __init__(self, days):
        self.lab, self.g, self.captain, self.days = Rom(), D.Bars(SEED), D.Diplomat(SEED), days
        self.lab.boot()
        self.p, self.at, self.wrong, self.n = TP.Port(self.lab, self.g, []), "chart", [], 0

    def fire(self, ready, what):
        self.lab.press(fire=True)
        self.lab.until(ready, 900, what)

    def quadrant(self):
        """The quadrant's screen, from wherever the ship is shown."""
        lab = self.lab
        if self.at == "port":
            self.p.go(TP.PI_LEAVE)
            self.fire(lambda: TP.ready(lab, TP.ROOM_QUAD), "the quadrant")
        elif self.at == "chart":
            self.fire(lambda: TP.ready(lab, TP.ROOM_QUAD), "the quadrant")
        self.at = "quad"

    def port(self, w):
        """The port of w, a day later if the ship was not in it."""
        lab = self.lab
        if self.at == "port":
            return
        self.quadrant()
        n = self.g.quad().worlds.index(w)
        while lab.z("qsel") != n:
            lab.press("R" if lab.z("qsel") < n else "L")
            lab.until(lambda: TP.ready(lab, TP.ROOM_QUAD), 300, "the next world")
        self.fire(lambda: TP.ready(lab, TP.ROOM_ORBIT), "orbit")
        self.fire(self.p.ready, "the port")
        self.at = "port"

    def jump(self, to):
        lab = self.lab
        if self.at != "chart":
            self.quadrant()
            lab.back()
        for axis, (up, down), n in (("curx", "RL", to[0]), ("cury", "DU", to[1])):
            while lab.z(axis) != n:
                lab.press(up if lab.z(axis) < n else down)
        self.fire(lambda: lab.quad_ready() and lab.z("phase") == 3 or lab.z("room") == ROOM_CARD, "the jump")
        self.at = "quad"

    def amount(self, item, n=None):
        """Fire on an item, the stick down to n of it, and fire."""
        lab, p = self.lab, self.p
        p.go(item)
        self.fire(p.ready, "the amount")
        while n is not None and lab.z("pn") > n:
            lab.press("D")
            lab.until(p.ready, 300, "one fewer")
        self.fire(p.ready, "the port")

    def step(self, a):
        lab, g, kind = self.lab, self.g, a[0]
        if kind == "answer":
            if a[1]:
                lab.press("D")
                lab.until(lab.card_ready, 200, "the other answer")
            self.fire(lab.card_ready, "what came of it")
            lab.press(fire=True)
            lab.until(self.p.ready if self.at == "port" else lambda: TP.ready(lab, TP.ROOM_QUAD), 600, "back from the card")
            return
        if kind == "jump":
            return self.jump(a[1])
        if kind == "dock":
            return self.port(a[1])
        if kind == "leave":
            return self.quadrant()
        self.port(g.docked)                         # home, on the first day
        if kind == "talk":
            self.p.go(TP.PI_TALK)
            self.fire(lab.card_ready, "the bar")
        elif kind == "take":
            self.p.go(TP.PI_JOB)
            self.fire(self.p.ready, "the job")
            if lab.z("pitem") == TP.PI_JOB and lab.z("pmode"):
                self.fire(self.p.ready, "taken")
        elif kind in ("buy", "sell"):
            self.amount(a[1], a[2])
        elif kind in ("refuel", "repair"):
            self.amount(TP.PI_FUEL if kind == "refuel" else TP.PI_REPAIR, a[1])
        elif kind == "upgrade":
            self.amount(ITEM[a[1]])
        else:
            raise AssertionError(a)

    def fly(self):
        g, lab, friends = self.g, self.lab, None
        while g.day <= self.days and not self.wrong:
            a = self.captain.choose(g)
            self.step(a)
            g.act(a)
            self.n += 1
            got, want = ship(lab), ship_of(g, 0)
            got.pop("dock"), want.pop("dock")
            day = lab.z("day") | lab.z("day", 1) << 8
            if g.card and (lab.z("room") != ROOM_CARD or g.card[0] == "bar" and lab.z("cid") != CARD[g.card[1]]):
                self.wrong.append((g.day, a, "no such card", lab.z("cid"), g.card))
            if got != want or day != g.day or lab.z("fuel") != g.fuel:
                self.wrong.append((a, {k: (got[k], want[k]) for k in got if got[k] != want[k]}, ("day", day, g.day), ("fuel", lab.z("fuel"), g.fuel)))
            if g.rep["drift"] == 3 and friends is None:
                friends = g.day
        return friends


def main():
    days = int(sys.argv[1]) if len(sys.argv) > 1 else 40
    f, r = Flight(days), []
    friends = f.fly()
    g = f.g
    r.append((not f.wrong, f"{f.n} steps by the stick to day {g.day}, the ship the model's after each: {g.credit} CR, {g.xp} XP, hull {g.hull}, "
              f"{f.lab.n} frames {f.wrong or ''}"))
    r.append((friends == 10 and g.rep == {"concord": 2, "drift": 3}, f"friends of the Drift on day {friends}, and the Concord's ports still open: {g.rep}"))
    r.append((not g.up["gun"] and not g.up["shield"], f"no gun and no shield: {g.up}"))
    f.lab.finish(r)
    report(r)


if __name__ == "__main__":
    main()
