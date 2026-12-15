"""The galaxy: 16 by 16 quadrants from a seed, with 24 written worlds over it.

A quadrant's two bytes (rng.quadrant_state) say its star, how many worlds,
a station, a nebula and how wild it is, as in m0/galaxy. Each world's kind,
tech and name come from `mix` of the seed and the world. Over that sea sit
the written worlds (WRITTEN), the same in every galaxy, the relay beacons
(BEACONS) and the blind spot (BLIND), where nothing is generated and the
chart shows only static.

The middle of the galaxy is the Concord's: its quadrants are tamer and its
beacons lit. The rest is the Drift's.

Names in WRITTEN are working names, to be settled with the deck (M5).
"""
from functools import lru_cache

from . import rng

W = H = 16
LETTERS = "ABCDEFGHIJKLMNOP"
KINDS = ["FARM", "MINE", "YARD", "CAPITAL", "OUTPOST", "FREE PORT"]
FARM, MINE, YARD, CAPITAL, OUTPOST, FREEPORT = range(6)
STARS = ["RED DWARF", "YELLOW", "WHITE", "BLUE GIANT"]
SYL = ["VE", "STA", "KOR", "AN", "NOR", "TI", "LA", "MER", "OS", "UN", "DRA", "SE",
       "RIN", "HA", "BEL", "QU", "ON", "IX", "ZA", "TOR", "AL", "EN", "GOR", "MI",
       "CAS", "DU", "PEL", "SOR", "VIN", "THE", "MAR", "LO"]
CONCORD_CENTRE = (7, 8)
CONCORD_REACH = 4               # Chebyshev distance from the centre: the Concord's
DANGER = {"concord": [0, 0, 0, 1], "drift": [0, 1, 2, 3]}

# (code, name, tier, kind, tech, power, what only it has)
WRITTEN = [
    ("H-9", "TOLLGATE", "port", CAPITAL, 7, "concord", "where you start; the Concord's ranks"),
    ("J-7", "MERIDIAN", "port", CAPITAL, 8, "concord", "the scholar (waypoint 5)"),
    ("F-6", "HALCYON YARD", "port", YARD, 7, "concord", "drives and shields"),
    ("K-11", "BRIGHTWATER", "port", FARM, 5, "concord", "grain, and the cheapest fuel"),
    ("E-10", "KESTREL STATION", "port", OUTPOST, 4, "concord", "the dealer: the torn log (waypoint 1)"),
    ("I-4", "NINEFOLD", "port", MINE, 5, "concord", "the cartographer's last port (waypoint 2)"),
    ("D-13", "SALTMARCH", "port", FREEPORT, 3, "drift", "the dealer again; Drift reader (waypoint 5)"),
    ("B-3", "LOW HARBOUR", "port", YARD, 6, "drift", "the Drift's yard; drives, shields, no questions"),
    ("C-8", "THE CHANDLERY", "wild", None, 0, "drift", "a wreck yard: salvage"),
    ("L-6", "LANTERN REACH", "wild", None, 0, "concord", "the dark beacon (waypoint 4)"),
    ("G-14", "COLDWELL", "wild", None, 0, "drift", "a frozen station"),
    ("N-12", "SHALE", "wild", None, 0, "drift", "an asteroid field: ore for the taking"),
    ("B-15", "THE ORCHARD", "wild", None, 0, "drift", "a farm gone wild"),
    ("O-8", "PILGRIM'S REST", "wild", None, 0, "drift", "a shrine; the robot remembers"),
    ("E-2", "MARROW", "wild", None, 0, "drift", "the first follower's wreck (waypoint 3)"),
    ("J-14", "GLASSHOUSE", "wild", None, 0, "drift", "a derelict garden ship"),
    ("P-15", "TINDER", "wild", None, 0, "drift", "a raiders' nest"),
    ("K-2", "HOLLOW", "wild", None, 0, "drift", "an empty station that answers hails"),
    ("A-11", "CINDER", "wild", None, 0, "drift", "a dark beacon the Drift keeps dark"),
    ("H-1", "DROVER'S CROSS", "wild", None, 0, "drift", "where convoys meet"),
    ("L-3", "THRESHOLD", "edge", None, 0, None, "the edge (waypoint 7)"),
    ("N-6", "LAST LIGHT", "edge", None, 0, None, "the second follower (waypoint 6)"),
    ("O-3", "QUIET", "edge", None, 0, None, "a buoy, still transmitting"),
    ("P-5", "THE LEE", "edge", None, 0, None, "a place to wait"),
]
BLIND = {(12, 3), (13, 3), (12, 4), (13, 4)}      # M-4, N-4, M-5, N-5
BLIND_HEART = (12, 3)                              # M-4: where the ship goes in

# Relay beacons: (code, lit at the start, who keeps it)
BEACONS = [("F-8", True, "concord"), ("J-9", True, "concord"), ("H-5", True, "concord"),
           ("K-12", True, "concord"), ("L-6", False, "concord"), ("A-11", False, "drift")]
LANTERN_POS = (11, 5)           # L-6: carries -1 day early news when lit
CINDER_POS = (0, 10)            # A-11: dark Drift beacon
LANTERN_REACH = 2               # Chebyshev radius of Lantern Reach's early news


def code(x, y):
    return f"{LETTERS[x]}-{y + 1}"


def parse(c):
    letter, num = c.split("-")
    return LETTERS.index(letter), int(num) - 1


def dist(a, b):
    """Quadrants between: the ship can jump on the diagonal."""
    return max(abs(a[0] - b[0]), abs(a[1] - b[1]))


def region(p):
    return "concord" if dist(p, CONCORD_CENTRE) <= CONCORD_REACH else "drift"


def name_from(h):
    n = ""
    for i in range(2 + (h & 1)):
        sy = SYL[(h >> (1 + 5 * i)) & 31]
        if len(n) + len(sy) <= 8:
            n += sy
    return n


class World:
    __slots__ = ("wid", "pos", "name", "kind", "tech", "tier", "power", "note")

    def __init__(self, wid, pos, name, kind, tech, tier="sea", power=None, note=""):
        self.wid, self.pos, self.name, self.kind, self.tech = wid, pos, name, kind, tech
        self.tier, self.power, self.note = tier, power or region(pos), note

    @property
    def market(self):
        return self.kind is not None

    def __repr__(self):
        return f"World({self.name} at {code(*self.pos)})"


class Quadrant:
    __slots__ = ("pos", "state", "star", "station", "nebula", "danger", "worlds", "blind", "written")

    def __repr__(self):
        return f"Quadrant({code(*self.pos)}: {len(self.worlds)} worlds, danger {self.danger})"


WRITTEN_AT = {parse(c): (c, n, t, k, tech, pw, note) for c, n, t, k, tech, pw, note in WRITTEN}
BEACON_AT = {parse(c): (lit, who) for c, lit, who in BEACONS}
assert not set(WRITTEN_AT) & BLIND


@lru_cache(maxsize=None)
def galaxy(seed):
    """Every quadrant, [y][x], and every world with a market, by wid."""
    quads = [[None] * W for _ in range(H)]
    for y in range(H):
        for x in range(W):
            quads[y][x] = make_quadrant(seed, x, y)
    return quads


def make_quadrant(seed, x, y):
    q = Quadrant()
    q.pos = (x, y)
    s = rng.quadrant_state(seed, y * W + x)
    b0, b1 = s & 0xFF, s >> 8
    q.state = s
    q.star = b0 & 3
    q.station = bool(b0 & 0x10)
    q.nebula = bool(b0 & 0x20) and bool(b1 & 0x40)      # a quarter of them
    q.blind = (x, y) in BLIND
    q.danger = DANGER[region((x, y))][b0 >> 6]
    q.written = WRITTEN_AT.get((x, y))
    q.worlds = []
    if q.blind:
        q.station = q.nebula = False
        q.danger = 0
        return q
    n = (b0 >> 2) & 3
    for i in range(n):
        h = rng.mix(seed, y * W + x, i)
        kind = (h & 0xFF) % 8                  # 6 kinds; 6 and 7 are barren rock
        kind = None if kind >= 6 else kind
        tech = 1 + ((h >> 8) & 7)
        q.worlds.append(World((y * W + x) * 4 + i, (x, y), name_from(h >> 3), kind, tech))
    if q.written:
        c, name, tier, kind, tech, power, note = q.written
        q.worlds.insert(0, World((y * W + x) * 4 + 3, (x, y), name, kind, tech, tier, power, note))
        q.worlds = q.worlds[:3]
        if tier == "port":
            q.danger = 0
        elif tier in ("wild", "edge"):
            q.danger = max(q.danger, 1)
    return q


def quadrant(seed, p):
    return galaxy(seed)[p[1]][p[0]]


@lru_cache(maxsize=None)
def markets(seed):
    """Every world with a market, in quadrant order."""
    return [w for row in galaxy(seed) for q in row for w in q.worlds if w.market]


def written_world(seed, name):
    for row in galaxy(seed):
        for q in row:
            for w in q.worlds:
                if w.name == name and w.tier != "sea":
                    return w
    raise KeyError(name)
