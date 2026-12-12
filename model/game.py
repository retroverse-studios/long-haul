"""Long Haul's rules: the reference the cartridge is checked against (M1).

A game is a ship in a galaxy made from a seed (galaxy.py), counted in days.
Time passes only when the player acts:

- jump to a quadrant within the drive's range: a day a quadrant, a fuel a
  quadrant. On arrival, raiders about (market.raiders) may find the ship:
  a card, answered by paying or fighting (decisions 2: fights are cards).
- dock at a world with a market in the quadrant: a day. Docked, buying,
  selling, refuelling, repairs, upgrades (at yards), taking and delivering
  work, and the story's steps are free.
- wait: a day.

What the ship knows of anywhere is the galaxy as it was `delay` days ago
(news at the speed of ships): the distance, or less through the lit relay
beacons. The world is a function of the day (market.py), so the news costs
nothing to work out.

Rank comes from experience: deliveries, discoveries, fights won, the story.
Reputation with the Concord and the Drift, 0 to 3 each, is kept apart.
The story is a spine of eight waypoints (SPINE); each needs what the open
world gives: money, rank, shields, parts, the longest drive.
"""
from . import galaxy as G
from . import market as M
from . import rng

FUEL_START, FUEL_MAX, TANK_UP = 20, 20, 10
HULL_MAX = 20
HOLD_MAX, HOLD_UP = 20, 10
CREDIT_START, CREDIT_MAX = 400, 65000
DRIVE_RANGE = [4, 6, 8]
REPAIR_PRICE = 8
MAX_JOBS = 3
MAX_IMPACTS = 8
MAX_DELAY = 30
NEWS_FRESH = 2                  # the chart shows news this old or less as fresh
START = "TOLLGATE"

RANKS = ["ROOKIE", "HAULER", "PILOT", "CAPTAIN", "COMMANDER", "LEGEND"]
RANK_XP = [0, 20, 50, 100, 170, 260]

# Upgrades: (what, price, where: "yard" any yard of tech 5+, or a written yard's name)
UPGRADES = {
    "tank": (300, "yard"), "hold": (300, "yard"),
    "shield": (250, "yard"), "gun": (200, "yard"),
    "drive": (900, "HALCYON YARD"), "scanner": (400, "HALCYON YARD"),
}
UPGRADE_MAX = {"tank": 1, "hold": 1, "shield": 3, "gun": 3, "drive": 2, "scanner": 1}

FOUND, STRANDED, DESTROYED = "FOUND", "STRANDED", "DESTROYED"
RAID_FIND = 160                 # in 256: raiders about find the ship

# The spine (SPEC.md, "The spine"): (flag set, the world it is at, docked or
# in the quadrant, what it needs, what it costs, experience)
SPINE = [
    ("log", "KESTREL STATION", "docked", {"credits": 150}, {"credits": 150}, 10),
    ("lastport", "NINEFOLD", "docked", {"flag": "log"}, {}, 20),
    ("follower1", "MARROW", "here", {"flag": "lastport", "shield": 1}, {}, 25),
    ("beacon", "LANTERN REACH", "here", {"flag": "follower1", "parts": 2}, {"parts": 2}, 25),
    ("scholar", "MERIDIAN", "docked", {"flag": "beacon", "rank": 3}, {}, 30),
    ("follower2", "LAST LIGHT", "here", {"flag": "scholar"}, {}, 30),
    ("edge", "THRESHOLD", "here", {"flag": "follower2", "drive": 2}, {}, 30),
]
STORY_FLAGS = [s[0] for s in SPINE]


class Game:
    def __init__(self, seed, start=START, noise=0):
        self.seed = seed & 0xFFFF or rng.START
        self.coin = rng.Coin(self.seed ^ 0x5A5A ^ noise)
        home = G.written_world(self.seed, start)
        self.pos = home.pos
        self.docked = home                     # a World, or None
        self.day = 1
        self.fuel, self.hull, self.credit = FUEL_START, HULL_MAX, CREDIT_START
        self.goods = [0] * M.N_GOODS
        self.jobs = []
        self.up = {k: 0 for k in UPGRADE_MAX}
        self.xp = 0
        self.rep = {"concord": 2, "drift": 1}
        self.flags = set()
        self.lit = {G.parse(c) for c, lit, _ in G.BEACONS if lit}
        self.charted = {(x, y) for y in range(G.H) for x in range(G.W)
                        if G.region((x, y)) == "concord" and (x, y) not in G.BLIND}
        self.impacts = []
        self.taken = set()                      # (world, board period) whose job was taken
        self.card = None                        # ("raid", strength)
        self.over = None
        self.log = []

    # -- what the ship is ----------------------------------------------------

    @property
    def rank(self):
        return max(i for i, x in enumerate(RANK_XP) if self.xp >= x)

    @property
    def range(self):
        return DRIVE_RANGE[self.up["drive"]]

    def fuel_max(self):
        return FUEL_MAX + TANK_UP * self.up["tank"]

    def hold_max(self):
        return HOLD_MAX + HOLD_UP * self.up["hold"]

    def hold_used(self):
        return sum(self.goods) + sum(j.units for j in self.jobs)

    def room(self):
        return self.hold_max() - self.hold_used()

    def quad(self, p=None):
        return G.quadrant(self.seed, p or self.pos)

    # -- the news --------------------------------------------------------------

    def delay(self, p):
        """Days old the news of quadrant p is: the distance, or through the lit
        beacons the distance to the nearest lit one from there, a day, and the
        nearest lit one's distance to the ship. At most MAX_DELAY."""
        d = G.dist(p, self.pos)
        if self.lit:
            via = (min(G.dist(p, b) for b in self.lit) + 1
                   + min(G.dist(self.pos, b) for b in self.lit))
            d = min(d, via)
        return min(d, MAX_DELAY)

    def seen_day(self, p):
        """The day the news of quadrant p was sent: never before day 0, the
        oldest news there is (and a day the cartridge can count)."""
        return max(0, self.day - self.delay(p))

    def known_price(self, w, g):
        """The price as the ship has heard it, and how old that is."""
        k = self.delay(w.pos)
        return M.price(self.seed, w, g, self.seen_day(w.pos), self.impacts), k

    def fresh(self, p):
        """The chart's news overlay: bright where the news is NEWS_FRESH days
        old or less (Concord space, near the lit beacons)."""
        return self.delay(p) <= NEWS_FRESH

    def heard_market(self, p):
        """The chart's market overlay: the best the news says a world in
        quadrant p pays for a good in the hold, as (margin, good, price), the
        margin being the price less the good's base; None if no world there
        buys any of it. The first, in world and good order, of the largest
        margin. Bright on the chart if it pays well (pays_well)."""
        best = None
        for w in self.quad(p).worlds:
            for gd in range(M.N_GOODS):
                if not self.goods[gd] or not M.trades(w, gd)[1]:
                    continue
                pr, _ = self.known_price(w, gd)
                m = pr - M.BASE[gd]
                if best is None or m > best[0]:
                    best = (m, gd, pr)
        return best

    def pays_well(self, p):
        """The market overlay's bright: a buyer there pays, as heard, more
        than a quarter above the usual price for something in the hold (about
        the best fifth of the buyers)."""
        best = self.heard_market(p)
        return best is not None and best[0] > M.BASE[best[1]] // 4

    def known_raiders(self, p):
        q = self.quad(p)
        return M.raiders(self.seed, p, q.danger, self.seen_day(p))

    def price(self, w, g):
        return M.price(self.seed, w, g, self.day, self.impacts)

    # -- what can be done --------------------------------------------------

    def legal(self):
        if self.over:
            return []
        if self.card:
            return [("answer", 0), ("answer", 1)]
        acts = [("wait",)]
        for y in range(G.H):
            for x in range(G.W):
                if self.can_jump((x, y)):
                    acts.append(("jump", (x, y)))
        if self.docked is None:
            for w in self.quad().worlds:
                if self.can_dock(w):
                    acts.append(("dock", w))
        else:
            acts += self.port_actions()
            acts.append(("leave",))             # back to the quadrant, for another world
        if self.spine_ready():
            acts.append(("spine",))
        return acts

    def can_jump(self, p):
        d = G.dist(p, self.pos)
        if d == 0 or d > self.range or d > self.fuel:
            return False
        if p in G.BLIND:
            return p == G.BLIND_HEART and "edge" in self.flags and self.up["drive"] == 2
        return True

    def can_dock(self, w):
        if not w.market:
            return False
        if w.power == "concord" and self.rep["concord"] == 0:
            return False                        # the Concord's ports are shut to you
        return True

    def port_actions(self):
        w, acts = self.docked, []
        for g in range(M.N_GOODS):
            sells, buys = M.trades(w, g)
            n = self.can_buy(g)
            if sells and n:
                acts.append(("buy", g, n))
            if buys and self.goods[g]:
                acts.append(("sell", g, self.goods[g]))
        fp = M.FUEL_PRICE[w.tech - 1]
        if self.fuel < self.fuel_max() and self.credit >= fp:
            acts.append(("refuel", min(self.fuel_max() - self.fuel, self.credit // fp)))
        if self.hull < HULL_MAX and self.credit >= REPAIR_PRICE:
            acts.append(("repair", min(HULL_MAX - self.hull, self.credit // REPAIR_PRICE)))
        for what, (cost, where) in UPGRADES.items():
            if self.up[what] < UPGRADE_MAX[what] and self.credit >= self.upgrade_cost(what) \
                    and self.yard_has(where):
                acts.append(("upgrade", what))
        job = M.board(self.seed, w, self.day)
        if job and (w.wid, self.day // M.JOB_DAYS) not in self.taken and len(self.jobs) < MAX_JOBS \
                and job.units <= self.room() and job.due > self.day:
            acts.append(("take",))
        return acts

    def cost(self, g, n):
        return M.trade(self.seed, self.docked, g, n, self.day, self.impacts, selling=False)

    def can_buy(self, g, cash=None):
        """The most units of g the hold and the credit (or cash) allow here."""
        cash = self.credit if cash is None else cash
        n = self.room()
        while n and self.cost(g, n) > cash:
            n -= 1
        return n

    def upgrade_cost(self, what):
        cost, _ = UPGRADES[what]
        return cost * (self.up[what] + 1) if what in ("drive", "shield", "gun") else cost

    def yard_has(self, where):
        w = self.docked
        if where == "yard":
            return w.kind == G.YARD and w.tech >= 5
        return w.name == where

    def spine_step(self):
        """The next waypoint, whether or not its needs are met: (index, entry), or None."""
        for i, s in enumerate(SPINE):
            if s[0] not in self.flags:
                return i, s
        return None

    def at_waypoint(self, entry):
        _, name, how, *_ = entry
        w = G.written_world(self.seed, name)
        if how == "docked":
            return self.docked is not None and self.docked.wid == w.wid
        return self.pos == w.pos

    def needs_met(self, needs):
        for k, v in needs.items():
            if k == "credits" and self.credit < v:
                return False
            if k == "flag" and v not in self.flags:
                return False
            if k == "shield" and self.up["shield"] < v:
                return False
            if k == "parts" and self.goods[M.PARTS] < v:
                return False
            if k == "rank" and self.rank < v:
                return False
            if k == "drive" and self.up["drive"] < v:
                return False
        return True

    def spine_ready(self):
        s = self.spine_step()
        return s is not None and self.at_waypoint(s[1]) and self.needs_met(s[1][3])

    # -- doing it ----------------------------------------------------------

    def allowed(self, a):
        """Is this action legal now? The same answer as `a in legal()`, quicker."""
        if self.over:
            return False
        kind = a[0]
        if self.card:
            return kind == "answer" and a[1] in (0, 1)
        if kind == "wait":
            return True
        if kind == "jump":
            return self.can_jump(a[1])
        if kind == "dock":
            return self.docked is None and a[1] in self.quad().worlds and self.can_dock(a[1])
        if kind == "spine":
            return self.spine_ready()
        if kind == "leave":
            return self.docked is not None
        if self.docked is None:
            return False
        if kind in ("buy", "sell"):
            _, g, n = a
            if n <= 0:
                return False
            sells, buys = M.trades(self.docked, g)
            if kind == "buy":
                return sells and n <= self.room() and self.cost(g, n) <= self.credit
            return buys and n <= self.goods[g]
        if kind == "refuel":
            return 0 < a[1] <= self.fuel_max() - self.fuel and \
                a[1] * M.FUEL_PRICE[self.docked.tech - 1] <= self.credit
        if kind == "repair":
            return 0 < a[1] <= HULL_MAX - self.hull and a[1] * REPAIR_PRICE <= self.credit
        return a in self.port_actions()

    def act(self, a):
        assert self.allowed(a), (a, self.day)
        self.log.append(a)
        kind = a[0]
        if kind == "answer":
            self._answer(a[1])
        elif kind == "wait":
            self.day += 1
        elif kind == "jump":
            self._jump(a[1])
        elif kind == "dock":
            self._dock(a[1])
        elif kind == "spine":
            self._spine()
        elif kind == "leave":
            self.docked = None                  # back to the quadrant screen
        else:
            self._port(a)
        self._check()

    def _jump(self, p):
        d = G.dist(p, self.pos)
        self.fuel -= d
        self.day += d
        self.pos = p
        self.docked = None
        if p not in self.charted:
            self.charted.add(p)
            self.xp += 1
        if p == G.BLIND_HEART:
            self.over = FOUND
            return
        q = self.quad()
        r = M.raiders(self.seed, p, q.danger, self.day)
        if r and self.rep["drift"] < 3 and self.coin.chance(RAID_FIND):
            self.card = ("raid", r)

    def _answer(self, i):
        _, strength = self.card
        self.card = None
        if i == 0:                              # pay them off
            cost = 40 * strength
            if self.credit >= cost:
                self.credit -= cost
            else:
                self.credit = 0
                self.hull -= 2 * strength
        else:                                   # fight
            odds = 96 + 40 * self.up["gun"] + 30 * self.up["shield"] + 10 * self.rank - 60 * strength
            odds = max(16, min(240, odds))
            if self.coin.chance(odds):
                self.credit = min(CREDIT_MAX, self.credit + 30 * strength)
                self.xp += 5 * strength
            else:
                self.hull -= max(1, 3 * strength - self.up["shield"])

    def _dock(self, w):
        self.docked = w
        self.day += 1
        keep = []
        for j in self.jobs:
            if j.dest.wid == w.wid:
                if self.day <= j.due:
                    self.credit = min(CREDIT_MAX, self.credit + j.pay)
                    self.xp += 5 if j.passenger else 3
            elif self.day <= j.due:             # late: the work is lost, and the hold freed
                keep.append(j)
        self.jobs = keep

    def _port(self, a):
        kind, w = a[0], self.docked
        if kind == "buy":
            _, g, n = a
            self.credit -= self.cost(g, n)
            self.goods[g] += n
            self._impact(w, g, -n)
        elif kind == "sell":
            _, g, n = a
            self.credit = min(CREDIT_MAX, self.credit + M.trade(self.seed, w, g, n, self.day, self.impacts))
            self.goods[g] -= n
            self._impact(w, g, n)
        elif kind == "refuel":
            self.credit -= a[1] * M.FUEL_PRICE[w.tech - 1]
            self.fuel += a[1]
        elif kind == "repair":
            self.credit -= a[1] * REPAIR_PRICE
            self.hull += a[1]
        elif kind == "upgrade":
            self.credit -= self.upgrade_cost(a[1])
            self.up[a[1]] += 1
        elif kind == "take":
            self.jobs.append(M.board(self.seed, w, self.day))
            self.taken.add((w.wid, self.day // M.JOB_DAYS))   # one a board, until it turns over
        else:
            raise ValueError(a)

    def _impact(self, w, g, n):
        self.impacts.append((w.wid, g, n, self.day))
        self.impacts = self.impacts[-MAX_IMPACTS:]

    def _spine(self):
        i, (flag, name, how, needs, costs, xp) = self.spine_step()
        if "credits" in costs:
            self.credit -= costs["credits"]
        if "parts" in costs:
            self.goods[M.PARTS] -= costs["parts"]
        self.flags.add(flag)
        self.xp += xp
        if flag == "beacon":                    # Lantern Reach lit: the Concord minds
            p = G.written_world(self.seed, name).pos
            self.lit.add(p)
            self.rep["concord"] = max(0, self.rep["concord"] - 1)
            for y in range(G.H):
                for x in range(G.W):
                    if G.dist((x, y), p) <= 2 and (x, y) not in G.BLIND:
                        self.charted.add((x, y))

    def _expire_jobs(self):
        """Work whose day has passed is lost, and its hold freed, wherever the
        ship is: otherwise an abandoned contract clogs the hold for good."""
        self.jobs = [j for j in self.jobs if j.due >= self.day]
        self.taken = {t for t in self.taken if t[1] == self.day // M.JOB_DAYS}

    def _check(self):
        self._expire_jobs()
        if self.over:
            return
        if self.hull <= 0:
            self.over = DESTROYED
        elif self.fuel <= 0 and not self.can_get_fuel():
            self.over = STRANDED

    def can_get_fuel(self):
        """Out of fuel: is there a market here to dock at, and money (or goods)
        to buy fuel with?"""
        here = [w for w in self.quad().worlds if self.can_dock(w)]
        if not here:
            return False
        if self.credit >= min(M.FUEL_PRICE[w.tech - 1] for w in here):
            return True
        return any(self.goods[g] and M.trades(w, g)[1] for w in here for g in range(M.N_GOODS))
