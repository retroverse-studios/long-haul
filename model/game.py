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

# Upgrades: (what, price, where: "yard" any yard of tech 5+, or written yard name(s))
UPGRADES = {
    "tank": (300, "yard"), "hold": (300, "yard"),
    "shield": (250, "yard"), "gun": (200, "yard"),
    "drive": (900, ("HALCYON YARD", "LOW HARBOUR")),
    "scanner": (400, ("HALCYON YARD", "LOW HARBOUR")),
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
# Alternate Drift routes for Concord-gated waypoints (SPEC.md, "Settled (2026-12-13)"):
# flag -> (world_name, how, needs, costs, xp)
SPINE_ALT = {
    "scholar": ("SALTMARCH", "docked", {"flag": "beacon", "credits": 300}, {"credits": 300}, 30),
}
BEACON_RELIGHT_PARTS = 2
BEACON_RELIGHT_XP = 15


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
        self.scanned = set()                    # world wids scanned in orbit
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
        nearest lit one's distance to the ship. At most MAX_DELAY.
        When Lantern Reach (L-6) is lit, quadrants within its reach (<= 2)
        carry early signals from the blind spot: -1 day (tomorrow's news),
        capped to its reach and to one day only (SPEC.md, 2026-12-06)."""
        if G.LANTERN_POS in self.lit and G.dist(p, G.LANTERN_POS) <= G.LANTERN_REACH and p not in G.BLIND:
            return -1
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
                if w.wid not in self.scanned:
                    acts.append(("scan", w))
            if self.can_relight():
                acts.append(("relight",))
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
        if isinstance(where, (tuple, list, set)):
            return w.name in where
        return w.name == where

    def can_relight(self):
        """Any dark beacon (Lantern Reach L-6 or Cinder A-11) can be relit
        in space whenever the ship carries 2 parts (SPEC.md, 2026-12-13)."""
        return (self.docked is None and self.pos in G.BEACON_AT
                and self.pos not in self.lit and self.goods[M.PARTS] >= BEACON_RELIGHT_PARTS)

    def scan_world(self, w):
        """Orbit scan (free): reveals kind/tech; with SCANNER upgrade also
        reveals current market prices before docking, or wild-space signal."""
        info = {"name": w.name, "kind": w.kind, "tech": w.tech, "prices": None, "signal": None}
        if self.up["scanner"] >= 1:
            if w.market:
                info["prices"] = {
                    g: self.price(w, g)
                    for g in range(M.N_GOODS) if any(M.trades(w, g))
                }
            else:
                info["signal"] = self.waypoint_hint(w.pos) or w.note or "NO SIGNAL"
        return info

    def waypoint_hint(self, p=None):
        """ORRY reading when visiting a wild-space/edge waypoint or dark beacon
        early, so exploration gives a clue instead of silence."""
        p = p or self.pos
        wr = G.WRITTEN_AT.get(p)
        if not wr:
            return None
        name = wr[1]
        if name == "CINDER" and G.CINDER_POS not in self.lit:
            if self.goods[M.PARTS] < BEACON_RELIGHT_PARTS:
                return "DARK DRIFT BEACON: BRING 2 PARTS TO RELIGHT"
            return "DARK DRIFT BEACON READY TO RELIGHT"
        if name == "LANTERN REACH" and G.LANTERN_POS not in self.lit:
            if self.goods[M.PARTS] < BEACON_RELIGHT_PARTS:
                return "DARK RELAY: BRING 2 PARTS TO RELIGHT"
            return "DARK RELAY READY TO RELIGHT"
        if name == "MARROW" and "follower1" not in self.flags:
            if self.up["shield"] < 1:
                return "DERELICT IN DEBRIS: NEED SHIELDS TO APPROACH"
            if "lastport" not in self.flags:
                return "WRECK SIGNAL MATCHES OLD CHARTS: CHECK NINEFOLD"
        if name == "LAST LIGHT" and "follower2" not in self.flags and "scholar" not in self.flags:
            return "ENCRYPTED LOG DATED TOMORROW: NEED A READER"
        if name == "THRESHOLD" and "edge" not in self.flags:
            if self.up["drive"] < 2:
                return "SIGNAL DRAG ON DRIVE: NEED TOP DRIVE"
            if "follower2" not in self.flags:
                return "SEALED EDGE: TRACE LAST LIGHT FIRST"
        return None

    def spine_step(self):
        """The next waypoint, whether or not its needs are met: (index, entry), or None."""
        for i, s in enumerate(SPINE):
            if s[0] not in self.flags:
                return i, s
        return None

    def _spine_routes(self, entry):
        """Primary route and optional Drift alternate for a spine entry."""
        flag, name, how, needs, costs, xp = entry
        if flag == "beacon" and G.LANTERN_POS in self.lit:
            # Already relit Lantern Reach early: no second parts cost needed
            needs = {k: v for k, v in needs.items() if k != "parts"}
            costs = {k: v for k, v in costs.items() if k != "parts"}
        routes = [(name, how, needs, costs, xp)]
        if flag in SPINE_ALT:
            routes.append(SPINE_ALT[flag])
        return routes

    def at_waypoint(self, entry):
        flag = entry[0]
        return any(self._at_route(r) for r in self._spine_routes(entry))

    def _at_route(self, route):
        name, how, *_ = route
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

    def _active_route(self):
        s = self.spine_step()
        if s is None:
            return None
        for route in self._spine_routes(s[1]):
            if self._at_route(route) and self.needs_met(route[2]):
                return s[1][0], route
        return None

    def spine_ready(self):
        return self._active_route() is not None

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
        if kind == "scan":
            return self.docked is None and a[1] in self.quad().worlds and a[1].wid not in self.scanned
        if kind == "relight":
            return self.can_relight()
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
        elif kind == "scan":
            self.scanned.add(a[1].wid)
        elif kind == "relight":
            self._relight()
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

    def _light_beacon(self, p):
        """Light beacon at p: chart within distance 2, drop keeper's rep by 1."""
        if p in self.lit:
            return
        self.lit.add(p)
        _, who = G.BEACON_AT[p]
        self.rep[who] = max(0, self.rep[who] - 1)
        for y in range(G.H):
            for x in range(G.W):
                if G.dist((x, y), p) <= 2 and (x, y) not in G.BLIND:
                    self.charted.add((x, y))

    def _relight(self):
        self.goods[M.PARTS] -= BEACON_RELIGHT_PARTS
        self._light_beacon(self.pos)
        self.xp += BEACON_RELIGHT_XP
        if self.pos == G.LANTERN_POS and "follower1" in self.flags and "beacon" not in self.flags:
            self.flags.add("beacon")
            self.xp += 10                       # total 25 XP, matching spine

    def _spine(self):
        flag, (name, how, needs, costs, xp) = self._active_route()
        if "credits" in costs:
            self.credit -= costs["credits"]
        if "parts" in costs:
            self.goods[M.PARTS] -= costs["parts"]
        self.flags.add(flag)
        self.xp += xp
        if flag == "beacon":                    # Lantern Reach lit: the Concord minds
            p = G.written_world(self.seed, name).pos
            self._light_beacon(p)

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
