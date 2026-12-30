"""The Drift Diplomat: a captain who makes friends in the bars, and fits no guns.

    python3 -m model.diplomat               # the voyage in the strategy guide, day by day
    python3 -m model.diplomat --many 200    # against the trader, in as many galaxies

The bars are in the cartridge and not in game.py, so their rules are here, as
rom/src/card.inc has them (CardStartBar, .r_brawl, .r_patrol). A talk is free,
one a port a day, and the coin says who is there. rom/tests/test_diplomat.py
flies the voyage by the stick and compares the ship at every port.
"""
import argparse

from . import galaxy as G
from . import game as GM
from . import market as M
from .players import Trader

SEED = 0xACE1
DAYS = 200
STANDOFF, MARSHAL, WAGER, SALVAGER = "standoff", "marshal", "wager", "salvager"
ROUND, ROUND_XP = 25, 2                     # a round for the bar: the price, and its experience
FINE = 35


class Bars(GM.Game):
    """The game, with TALK in the bars."""

    def __init__(self, *a, **k):
        super().__init__(*a, **k)
        self.talked = None                      # (day, world) of the last talk

    def can_talk(self):
        return self.docked is not None and not self.card and self.talked != (self.day, self.docked.wid)

    def allowed(self, a):
        return self.can_talk() if a[0] == "talk" else super().allowed(a)

    def act(self, a):
        if a[0] != "talk":
            return super().act(a)
        assert self.can_talk()
        self.log.append(a)
        self.talked = (self.day, self.docked.wid)
        who = self.coin.rand8() & 3
        self.card = ("bar", [MARSHAL if G.region(self.pos) == "concord" else STANDOFF] * 2 + [WAGER, SALVAGER])
        self.card = ("bar", self.card[1][who])

    def _answer(self, i):
        if self.card[0] != "bar":
            return super()._answer(i)
        who, self.card = self.card[1], None
        if who == STANDOFF:
            if i == 0:
                raise NotImplementedError("this captain buys the round")
            if self.credit >= ROUND:
                self.credit -= ROUND
                self.xp += ROUND_XP
                self.rep["drift"] = min(3, self.rep["drift"] + 1)
        elif who == MARSHAL:
            if i == 1:                          # slip out: the Drift hears of it, and so does the Concord
                self.rep["concord"] = max(0, self.rep["concord"] - 1)
                self.rep["drift"] = min(3, self.rep["drift"] + 1)
            elif self.rep["concord"] >= 2 or self.rank >= 2:
                self.rep["concord"] = min(3, self.rep["concord"] + 1)
                self.xp += 4
            else:
                self.credit = max(0, self.credit - FINE)
        elif i == 0:
            raise NotImplementedError("this captain leaves the dice and the salvager alone")


class Diplomat(Trader):
    name = "diplomat"
    order = ["hold", "tank", "drive", "drive", "scanner"]       # no shield and no gun

    def answer(self, g):
        kind, who = g.card
        if kind != "bar":
            return ("answer", 0)                # pays, until they are friends
        if who == MARSHAL:                      # never down to 0: the Concord's ports would shut
            return ("answer", 1 if g.rep["concord"] >= 2 else 0)
        return ("answer", 1)

    def at_port(self, g):
        if g.rep["drift"] < 3 and g.can_talk() and g.credit >= ROUND:
            return ("talk",)
        return super().at_port(g)

    def upgrade(self, g):
        for what in self.order:
            if g.up[what] < GM.UPGRADE_MAX[what] and g.allowed(("upgrade", what)) \
                    and g.credit - g.upgrade_cost(what) >= 500:
                return ("upgrade", what)
        return None


def voyage(seed=SEED, days=DAYS, captain=Diplomat, noise=0):
    """The game, and the steps of it: (day, action)."""
    g, p, steps = Bars(seed, noise=noise), captain(seed), []
    while not g.over and g.day <= days and len(steps) < 20000:
        a = p.choose(g)
        steps.append((g.day, a, g.card))
        g.act(a)
    return g, steps


def worth(g):
    """The money, and what was paid for the upgrades."""
    paid = sum(GM.UPGRADES[k][0] * (sum(range(1, n + 1)) if k in ("drive", "shield", "gun") else n) for k, n in g.up.items())
    return g.credit + paid


def tell():
    g, p = Bars(SEED), Diplomat(SEED)
    while not g.over and g.day <= DAYS:
        a, was = p.choose(g), (g.credit, g.card)
        where = g.docked.name if g.docked else G.label(g.pos) if hasattr(G, "label") else g.pos
        g.act(a)
        what = " ".join(str(getattr(x, "name", M.GOODS[x] if a[0] in ("buy", "sell") and i == 1 else x)) for i, x in enumerate(a))
        print(f"day {g.day:3}  {str(where):16} {what:26} cr {was[0]:5} -> {g.credit:5}  fuel {g.fuel:2}  hold {g.hold_used():2}/{g.hold_max()}"
              f"  xp {g.xp:3}  rep C{g.rep['concord']} D{g.rep['drift']}" + (f"  {g.card}" if g.card else "") + (f"  was {was[1]}" if was[1] else ""))
    print(g.over, "day", g.day, "credit", g.credit, GM.RANKS[g.rank], g.xp, "charted", len(g.charted), "worth", worth(g), g.up, "hull", g.hull)


def many(n):
    def mid(xs):
        return sorted(xs)[len(xs) // 2]
    for captain in (Trader, Diplomat):
        ends = [voyage(s, captain=captain) for s in range(1, n + 1)]
        games = [g for g, _ in ends]
        raids = [sum(1 for _, a, c in st if c and c[0] == "raid") for _, st in ends]
        print(f"{captain.name}: {n} galaxies, {DAYS} days. Lost {sum(1 for g in games if g.over)}. Worth: middle {mid([worth(g) for g in games])}, "
              f"lowest tenth {sorted(worth(g) for g in games)[n // 10]}, best tenth {sorted(worth(g) for g in games)[-n // 10]}. "
              f"Raiders met: middle {mid(raids)}. Charted: middle {mid([len(g.charted) for g in games])}. Experience: middle {mid([g.xp for g in games])}")
        if captain is Diplomat:
            when = []
            for s in range(1, n + 1):
                g, p = Bars(s), captain(s)
                while not g.over and g.day <= DAYS and g.rep["drift"] < 3:
                    g.act(p.choose(g))
                when.append(g.day)
            print(f"  friends of the Drift on day: middle {mid(when)}, latest tenth {sorted(when)[-n // 10]}")


if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    ap.add_argument("--many", type=int, default=0)
    n = ap.parse_args().many
    many(n) if n else tell()
