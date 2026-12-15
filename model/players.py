"""Test captains: they play the model so it can be measured (M1).

They see the galaxy as the player does: prices, shortages and raiders as
the news has them, `delay` days old (Game.known_price, known_raiders). Only
the market they are docked at is fresh.

- Trader: buys where a good is made and sells where the news says it pays
  most a day of travel; takes the work on the boards; upgrades when rich.
- Story: a trader that follows the spine. When the next waypoint's needs
  are met it goes there; until then it works toward them: money, rank,
  shields, parts, the long drive.
"""
from . import galaxy as G
from . import game as GM
from . import market as M

UPGRADE_ORDER = ["hold", "tank", "shield", "gun", "drive", "shield", "drive", "gun", "scanner"]


class Trader:
    name = "trader"
    reserve = 60                        # credit kept back for fuel
    takes_jobs = True

    def __init__(self, seed):
        self.target = None              # (world, why)
        self.plan_good = None

    # -- answers -------------------------------------------------------------
    def answer(self, g):
        _, strength = g.card
        odds = 96 + 40 * g.up["gun"] + 30 * g.up["shield"] + 10 * g.rank - 60 * strength
        cost = 40 * strength
        if g.credit >= cost and (odds < 128 or g.hull <= 3 * strength + 2):
            return ("answer", 0)
        return ("answer", 1)

    # -- the turn ---------------------------------------------------------
    def choose(self, g):
        if g.card:
            return self.answer(g)
        if g.allowed(("spine",)):
            return ("spine",)
        if g.docked:
            a = self.at_port(g)
            if a:
                return a
            self.target = self.plan(g)
        if self.target is None:
            self.target = self.plan(g)
        if self.target is None:
            return ("wait",)
        w = self.target[0]
        if g.pos == w.pos:
            if g.docked is None and g.allowed(("dock", w)):
                return ("dock", w)
            if g.docked is not None and g.docked.wid != w.wid and w.market:
                return ("leave",)       # another world here: back to the quadrant
            if not w.market:            # a waypoint in the open: arrived
                self.target = None
                return ("wait",)
            self.target = None
            return ("wait",)
        a = self.hop(g, w.pos)
        if a == ("wait",) and g.docked is None:
            here = [m for m in g.quad().worlds if g.can_dock(m)]
            if here:                    # out of fuel, or cut off: put in here
                return ("dock", here[0])
        return a

    def hop(self, g, dest):
        """The next jump toward dest, within range and fuel, making for fuel
        when the tank would not reach a market after this one."""
        best = None
        for d in range(1, g.range + 1):
            for dx in range(-d, d + 1):
                for dy in range(-d, d + 1):
                    p = (g.pos[0] + dx, g.pos[1] + dy)
                    if max(abs(dx), abs(dy)) != d or not (0 <= p[0] < G.W and 0 <= p[1] < G.H):
                        continue
                    if not g.can_jump(p):
                        continue
                    left = g.fuel - d
                    if left < 4 and not any(w.market and g.can_dock(w) for w in g.quad(p).worlds):
                        continue                    # do not run dry in the open
                    risk = g.known_raiders(p)
                    key = (G.dist(p, dest), risk, d)
                    if best is None or key < best[0]:
                        best = (key, p)
        if best is None:
            return ("wait",)
        return ("jump", best[1])

    def protected(self, g):
        """Goods not to sell: the story captain keeps the parts it still needs."""
        return set()

    def at_port(self, g):
        w, keep = g.docked, self.protected(g)
        for gd in range(M.N_GOODS):                 # sell what this world buys
            if gd not in keep and g.goods[gd] and M.trades(w, gd)[1]:
                return ("sell", gd, g.goods[gd])
        if g.fuel < g.fuel_max():
            fp = M.FUEL_PRICE[w.tech - 1]
            n = min(g.fuel_max() - g.fuel, g.credit // fp)
            if n > 0:
                return ("refuel", n)
        if g.hull < GM.HULL_MAX - 4 and g.credit >= GM.REPAIR_PRICE * 8:
            n = min(GM.HULL_MAX - g.hull, (g.credit - self.reserve) // GM.REPAIR_PRICE)
            if n > 0:
                return ("repair", n)
        a = self.upgrade(g)
        if a:
            return a
        if self.takes_jobs and g.allowed(("take",)):
            job = M.board(g.seed, w, g.day)
            if G.dist(job.dest.pos, g.pos) <= g.range * 2:
                return ("take",)
        a = self.buy(g)
        if a:
            return a
        return None

    def upgrade(self, g):
        for what in UPGRADE_ORDER:
            if g.up[what] < GM.UPGRADE_MAX[what] and g.allowed(("upgrade", what)) \
                    and g.credit - g.upgrade_cost(what) >= 500:
                return ("upgrade", what)
        return None

    def best_sale(self, g, gd, units, pay):
        """Where the news says gd pays most a day of travel: (gain a day, world)."""
        best = None
        for m in G.markets(g.seed):
            if not M.trades(m, gd)[1] or m.wid == g.docked.wid:
                continue
            d = G.dist(m.pos, g.pos)
            if d > 3 * g.range or not g.can_dock(m):
                continue
            p, _ = g.known_price(m, gd)
            gain = (p - pay) * units
            if gain <= 0:
                continue
            per_day = gain * 8 // (d + 2)
            if best is None or per_day > best[0]:
                best = (per_day, m)
        return best

    def buy(self, g):
        w = g.docked
        best = None
        cash = g.credit - self.reserve
        for gd in range(M.N_GOODS):
            if not M.trades(w, gd)[0]:
                continue
            p = g.price(w, gd)
            units = g.can_buy(gd, cash) if cash > 0 else 0
            if units <= 0:
                continue
            p = g.cost(gd, units) // units          # the average, as the price rises
            sale = self.best_sale(g, gd, units, p)
            if sale and (best is None or sale[0] > best[0]):
                best = (sale[0], gd, units, sale[1])
        if best:
            self.target = (best[3], "sell")
            return ("buy", best[1], best[2])
        return None

    def plan(self, g):
        """Where next: the work aboard first, then the goods aboard, then the
        best market heard of to buy at."""
        if g.jobs:
            j = min(g.jobs, key=lambda j: j.due)
            return (j.dest, "deliver")
        for gd in range(M.N_GOODS):
            if g.goods[gd] and g.docked:
                s = self.best_sale(g, gd, g.goods[gd], 0)
                if s:
                    return (s[1], "sell")
        here = g.docked
        near = [m for m in G.markets(g.seed) if m is not here and g.can_dock(m)
                and 0 < G.dist(m.pos, g.pos) <= 2 * g.range and m.pos in g.charted]
        if not near:
            near = [m for m in G.markets(g.seed) if m is not here and g.can_dock(m)]
        def sell_here_value(m):                  # what it makes, cheap, as heard
            v = 0
            for gd in M.SELLS[m.kind]:
                p, _ = g.known_price(m, gd)
                v = max(v, M.BASE[gd] * 13 // 10 - p)
            return v * 8 // (G.dist(m.pos, g.pos) + 2)
        return (max(near, key=lambda m: (sell_here_value(m), -m.wid)), "buy")


class Story(Trader):
    name = "story"

    def protected(self, g):
        s = g.spine_step()
        if s and s[1][3].get("parts", 0):
            return {M.PARTS}
        return set()

    def _pick_route(self, g, entry):
        """Pick the Concord route or the Drift alternate when Concord ports are shut
        or the Drift route is already affordable."""
        routes = g._spine_routes(entry)
        for r in routes:
            w = G.written_world(g.seed, r[0])
            if (r[1] != "docked" or g.can_dock(w)) and g.needs_met(r[2]):
                return r
        # Neither met yet: prefer a reachable one (Drift alternate if Concord shut)
        for r in routes:
            w = G.written_world(g.seed, r[0])
            if r[1] != "docked" or g.can_dock(w):
                return r
        return routes[0]

    def _yard(self, g):
        """Halcyon Yard if Concord is open, else Low Harbour (the Drift yard)."""
        hal = G.written_world(g.seed, "HALCYON YARD")
        return hal if g.can_dock(hal) else G.written_world(g.seed, "LOW HARBOUR")

    def choose(self, g):
        if not g.card and not g.over:
            s = g.spine_step()
            if s:
                i, entry = s
                name, how, needs, costs, xp = self._pick_route(g, entry)
                w = G.written_world(g.seed, name)
                if g.needs_met(needs) and g.credit >= costs.get("credits", 0) + self.reserve and self.reachable(g):
                    if g.allowed(("spine",)):
                        return ("spine",)
                    if g.docked and g.docked.wid != w.wid:
                        a = self.at_port_light(g)
                        if a:
                            return a
                    self.target = (w, "story")
                    if g.pos == w.pos and how == "docked" and g.docked is None:
                        return ("dock", w)
                    if g.pos != w.pos:
                        return self.hop(g, w.pos)
            elif g.allowed(("jump", G.BLIND_HEART)):
                return ("jump", G.BLIND_HEART)
            elif "edge" in g.flags:
                if g.docked:
                    a = self.at_port_light(g)
                    if a:
                        return a
                return self.hop(g, G.BLIND_HEART)
        return super().choose(g)

    def reachable(self, g):
        return g.fuel >= 6 or g.docked

    def at_port_light(self, g):
        """Docked on the way: sell what the story can spare, fuel and repairs."""
        w, keep = g.docked, self.protected(g)
        for gd in range(M.N_GOODS):
            if gd not in keep and g.goods[gd] and M.trades(w, gd)[1]:
                return ("sell", gd, g.goods[gd])
        if g.fuel < g.fuel_max():
            n = min(g.fuel_max() - g.fuel, g.credit // M.FUEL_PRICE[w.tech - 1])
            if n > 0:
                return ("refuel", n)
        if g.hull < GM.HULL_MAX - 4:
            n = min(GM.HULL_MAX - g.hull, g.credit // GM.REPAIR_PRICE)
            if n > 0:
                return ("repair", n)
        return None

    def upgrade(self, g):
        """Buy what the story needs first, as soon as it is affordable."""
        s = g.spine_step()
        if s:
            needs = s[1][3]
            for what in ("shield", "drive"):
                if g.up[what] < needs.get(what, 0) and g.allowed(("upgrade", what)) \
                        and g.credit - g.upgrade_cost(what) >= 100:
                    return ("upgrade", what)
            if s[1][0] in ("edge",) or "scholar" in g.flags:
                if g.up["drive"] < 2 and g.allowed(("upgrade", "drive")) \
                        and g.credit - g.upgrade_cost("drive") >= 100:
                    return ("upgrade", "drive")
        return super().upgrade(g)

    def buy(self, g):
        s = g.spine_step()
        if s and s[1][3].get("parts", 0) > g.goods[M.PARTS] and M.trades(g.docked, M.PARTS)[0]:
            n = s[1][3]["parts"] - g.goods[M.PARTS]
            if g.allowed(("buy", M.PARTS, n)):
                return ("buy", M.PARTS, n)
        return super().buy(g)

    def plan(self, g):
        s = g.spine_step()
        if s:
            needs = s[1][3]
            if needs.get("shield", 0) > g.up["shield"] or needs.get("drive", 0) > g.up["drive"]:
                what = "drive" if needs.get("drive", 0) > g.up["drive"] else "shield"
                if g.credit >= g.upgrade_cost(what) + 100:
                    return (self._yard(g), "upgrade")
            if needs.get("parts", 0) > g.goods[M.PARTS]:
                n = needs["parts"] - g.goods[M.PARTS]
                # earn first if it cannot pay, and make room if the hold is full
                if g.credit >= 200 + 80 * n and g.room() >= n:
                    return (self._yard(g), "parts")
        return super().plan(g)


def play(seed, captain=Story, days=1500, steps=20000):
    g = GM.Game(seed)
    p = captain(seed)
    n = 0
    while not g.over and g.day < days and n < steps:
        g.act(p.choose(g))
        n += 1
    return g
