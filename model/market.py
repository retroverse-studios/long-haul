"""Markets, shortages, raiders and work: functions of the seed, the place
and the day, never stored (decisions 1).

So the news is free: what the ship knows of a world d days away is
`price(..., day - d)`. The one thing the player changes, a market sold into
or bought from, is kept as a short list of impacts that fade (Game.impacts),
the only market state the cartridge stores.

All sums are whole numbers, small, meant for the 6507: a price is a byte,
the divisions are by powers of 2 or read from tables (rom/tools/market.py).
"""
from . import galaxy as G
from . import rng

GOODS = ["GRAIN", "ORE", "PARTS", "MEDICINE", "LUXURIES"]
N_GOODS = len(GOODS)
GRAIN, ORE, PARTS, MEDICINE, LUXURIES = range(N_GOODS)
BASE = [20, 30, 50, 70, 90]

# What each kind of world sells (makes) and buys
SELLS = {G.FARM: {GRAIN}, G.MINE: {ORE}, G.YARD: {PARTS}, G.CAPITAL: {MEDICINE},
         G.FREEPORT: {LUXURIES, PARTS}, G.OUTPOST: set()}
BUYS = {G.FARM: {PARTS, MEDICINE, LUXURIES}, G.MINE: {GRAIN, PARTS, MEDICINE},
        G.YARD: {ORE, GRAIN, LUXURIES}, G.CAPITAL: {GRAIN, ORE, PARTS, LUXURIES},
        G.FREEPORT: {GRAIN, MEDICINE, ORE}, G.OUTPOST: {GRAIN, MEDICINE, PARTS}}

DRIFT_DAYS = 4                  # prices hold this long, then move
SHORT_EPOCH = 12                # a world may run short once in this many days
SHORT_DAYS = 10                 # and it lasts this long, easing
IMPACT_STEP = 4                 # every 4 units traded moves the price a step
IMPACT_DAYS = 8                 # and the step fades in this many days
RAID_DAYS = 5                   # raiders move on this often
JOB_DAYS = 6                    # a board changes this often
FUEL_PRICE = [8, 7, 6, 6, 5, 5, 4, 4]      # by tech 1-8
ASK = 7                         # a world asks this many tenths of the base for what it makes
PAY = 10                        # and pays this many tenths for what it buys
DRIFT = 16                       # prices drift up to this many fortieths of the base either way (a power of 2)


def trades(w, g):
    """(sells, buys) the good here."""
    if not w.market:
        return False, False
    return g in SELLS[w.kind], g in BUYS[w.kind]


def shortage(seed, w, g, day):
    """The extra a world short of g pays on this day, or 0."""
    if not trades(w, g)[1]:
        return 0
    extra = 0
    for epoch in (day // SHORT_EPOCH, day // SHORT_EPOCH - 1):   # one may run on into the next
        if epoch < 0:
            continue
        h = rng.mix(seed, w.wid, g, epoch, 0x51)
        if h & 15:
            continue
        start = epoch * SHORT_EPOCH + ((h >> 4) & 7)        # days 0-7 of the epoch
        age = day - start
        if 0 <= age < SHORT_DAYS:
            extra = max(extra, BASE[g] - age * BASE[g] // SHORT_DAYS)
    return extra


def price(seed, w, g, day, impacts=()):
    """What the world asks (if it sells g) or pays (if it buys), or 0."""
    sells, buys = trades(w, g)
    if not (sells or buys):
        return 0
    b = BASE[g]
    p = b * ASK // 10 if sells else b * PAY // 10
    p += (8 - w.tech) * b // 40 if sells else 0          # low tech makes dearly
    drift = (rng.mix(seed, w.wid, g, day // DRIFT_DAYS) & (2 * DRIFT - 1)) - DRIFT
    p += drift * b // 40
    p += shortage(seed, w, g, day)
    for wid, good, amount, when in impacts:   # amount: units the ship sold here (+) or bought (-)
        if wid == w.wid and good == g and 0 <= day - when < IMPACT_DAYS:
            steps = abs(amount) // IMPACT_STEP
            fade = IMPACT_DAYS - (day - when)
            p += (-1 if amount > 0 else 1) * (steps * b * fade >> 7)   # a step is a sixteenth of the base, fading
    return max(1, min(255, p))


def trade(seed, w, g, n, day, impacts=(), selling=True):
    """What n units fetch (selling) or cost (buying), all told. The price moves
    as the trade goes: a step of a twentieth of the base every IMPACT_STEP
    units, down when selling, up when buying, as the impact it leaves."""
    p, step = price(seed, w, g, day, impacts), BASE[g] // 20
    total = 0
    for i in range(n):
        k = i // IMPACT_STEP * step
        total += max(1, p - k) if selling else p + k
    return total


def raiders(seed, pos, base_danger, day):
    """Raiders about in this quadrant on this day: 0 to 3. They come and go
    every RAID_DAYS days, more often where it is wild."""
    if base_danger == 0:
        return 0
    h = rng.mix(seed, pos[1] * G.W + pos[0], day // RAID_DAYS, 0x7A)
    return base_danger if (h & 3) < base_danger else 0


class Job:
    __slots__ = ("src", "dest", "units", "pay", "due", "passenger")

    def __init__(self, src, dest, units, pay, due, passenger):
        self.src, self.dest, self.units, self.pay, self.due, self.passenger = \
            src, dest, units, pay, due, passenger

    def key(self):
        return (self.src, self.dest, self.units, self.pay, self.due, self.passenger)

    def __eq__(self, other):
        return isinstance(other, Job) and self.key() == other.key()

    def __hash__(self):
        return hash(self.key())

    def __repr__(self):
        what = "a passenger" if self.passenger else f"{self.units} units"
        return f"Job({what} to {self.dest.name} by day {self.due}, {self.pay} cr)"


def board(seed, w, day):
    """The job on the world's board on this day, or None. A board turns over
    every JOB_DAYS days; three times in four it has something."""
    if not w.market:
        return None
    period = day // JOB_DAYS
    h = rng.mix(seed, w.wid, period, 0x30)
    if (h & 3) == 0:
        return None
    near = [m for m in G.markets(seed) if m is not w and 0 < G.dist(m.pos, w.pos) <= 6]
    if not near:
        return None
    dest = near[(h >> 2) % len(near)]
    d = G.dist(dest.pos, w.pos)
    passenger = bool(h & 0x4000)
    units = 0 if passenger else 2 + ((h >> 8) & 7)
    pay = 12 * d * (units + 4) // (2 if passenger else 1)
    due = period * JOB_DAYS + JOB_DAYS + 3 * d + 2
    return Job(w, dest, units, pay, due, passenger)
