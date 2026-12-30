"""The report of a voyage: what its link holds after the #.

    python3 tools/report.py CODE         read one back
    python3 tools/report.py check        has the galaxy changed since the edition it is known by?

The report page (site/long-haul in the reports repo) reads the same letters.

The cartridge keeps a ledger as a voyage goes (src/log.inc, which Log is in
Python): what each good made after its cost, the jobs, what was found, the
fuel, the repairs, the upgrades and everything else that was paid; and the
STOPS, a quadrant at a time, with what was made at each. Nothing is worked out
again on the page but the worlds' names, which come from the seed.

The first letter is the game: H is Long Haul. Then a string of bits, high bit
first, 0s to the end of its last byte, six bits a letter in SAFE:

  3      the edition (EDITION)
  1      was the voyage loaded? Then the ledger is only from there on
  4      what is left out of the stops: 0 nothing, 1 some only passed through,
         2 and up some that made less than twice UNIT, four times, and so on
  3      how it ended, in the order of ENDINGS
  8      the voyage's own number, by chance
  16     the seed
  11     the day
  16     the credits
  9      the experience, 511 at most
  9      the upgrades: tank 1, hold 1, shields 2, guns 2, drive 2, scanner 1
  7      the search: a bit for each step of the story done, the first the lowest
  6      the beacons lit, in the galaxy's order, the first the lowest
  8      the quadrants charted, 255 at most
  27     only if loaded: the day it was, 11, and the credits, 16
  10     what the goods in the hold cost
  5 x 11 what each good made: 1 if it lost, and how much
  6 x 10 jobs, found; fuel, repairs, upgrades and the rest, which were paid
  8      how many stops there were, 255 at most
  6      how many are sent
  then   for each stop:
         8   the quadrant, y * 16 + x
         1   docked? then 2: which of its worlds, in the galaxy's order
         1   was money made or lost? then 3: what made the most of it, in the
             order of WHAT; 1: a loss; 6: how much, in eights of a credit
  last   on a byte of its own, a check: CHECK and every byte before it, added up, the low 8 bits

"How much" is a small floating number: exponent and mantissa, 4 and 6 bits, or
3 and 3 for a stop. An exponent of 0 is the mantissa as it is; e is the mantissa
with a 1 before it, times 2 to the e - 1. So it is a little under the truth,
never by more than one part in 64, or in 8 for a stop.

The code has room for MOST bytes. If the stops do not fit, quadrants that were
only passed through go first, and then the stops that made or lost least: less
than twice UNIT, then four times and so on, the oldest first, until the rest
fit. The first and the last are always sent, and the ledger is always of the
whole voyage. The cartridge has room for the last RING stops.

**The edition.** A report made today has to read the same in a year, so the
page keeps every edition it was ever given. When a release makes other
galaxies, or other names: give EDITION the next number, add its fingerprint to
EDITIONS, and run `make voyagerules` in the reports repo.
"""
import hashlib
import json
import os
import re
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
from model import galaxy as G  # noqa: E402
from model import game as GM  # noqa: E402
from model import market as M  # noqa: E402

SAFE = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_"
GAME, CHECK, MOST = "H", 0xA5, 95
EDITION = 1
EDITIONS = {1: "4ff1e9d30a96bed2"}
ENDINGS = ["FLYING", "SEALED", "OPENED", "STRANDED", "DESTROYED"]
FLYING, SEALED, OPENED, STRANDED, DESTROYED = range(5)
JOBS, FOUND, FUEL, REPAIR, UPGRADE, PAID = range(5, 11)     # the ledger's accounts, after the five goods
WHAT = ["grain", "ore", "parts", "medicine", "luxuries", "jobs", "found"]
UPS = [("tank", 1), ("hold", 1), ("shield", 2), ("gun", 2), ("drive", 2), ("scanner", 1)]
RING = 128                                                  # stops the cartridge has room for
UNIT = 8                                                    # credits, for a stop
STOP_BITS = 8 * (MOST - 1) - 240                            # what is left for the stops
LOAD_BITS = 27


# ---------------------------------------------------------------- the ledger

class Log:
    """What the cartridge keeps. `s` is the ship at that moment: .day, .credit, .goods and .pos."""

    def __init__(self, seed, number, s, world=None, loaded=False):
        self.seed, self.number, self.loaded = seed, number, loaded
        self.day0, self.credit0, self.credit = s.day, s.credit, s.credit
        self.basis = [n * b if loaded else 0 for n, b in zip(s.goods, M.BASE)]
        self.total = [0] * 11
        self.stops, self.count = [], 0
        self.append(s)
        if world is not None:
            self.stops[-1]["world"] = world

    def append(self, s):
        self.stops.append(dict(at=s.pos, world=None, made=0, what=0, big=0))
        del self.stops[:-RING]
        self.count = min(255, self.count + 1)

    def diff(self, s):
        d, self.credit = s.credit - self.credit, s.credit
        return d

    def add(self, account, n):
        self.total[account] += n
        if account <= FOUND and n:
            t = self.stops[-1]
            t["made"] += n
            if abs(n) >= t["big"]:
                t["big"], t["what"] = abs(n), account

    def arrive(self, s):
        """In a quadrant, just come or come back to: whatever changed since was found, or paid."""
        d = self.diff(s)
        self.add(PAID if d < 0 else FOUND, d)
        if self.stops[-1]["at"] != s.pos:
            self.append(s)

    def gone(self, g):
        """Goods that went some other way than a sale: what they cost was paid."""
        self.total[PAID] -= self.basis[g]
        self.basis[g] = 0

    def close(self, s):
        """The report is wanted."""
        self.arrive(s)
        for g in range(5):
            if not s.goods[g]:
                self.gone(g)

    def dock(self, s, world):
        """Docked, a day on, and paid for the jobs that were for here."""
        if self.stops[-1]["world"] not in (None, world):
            self.append(s)
        self.stops[-1]["world"] = world
        self.add(JOBS, self.diff(s))

    def trade(self, s, item, n=0):
        """At a port, a good (0 to 4, and how many), or an account from FUEL on."""
        if item < 5 and s.goods[item] == n:
            self.gone(item)
        d = self.diff(s)
        if item > 4:
            self.add(item, d)
        elif d < 0:
            self.basis[item] -= d
        else:
            part = self.basis[item] * n // (s.goods[item] + n)
            self.basis[item] -= part
            self.add(item, d - part)


# ---------------------------------------------------------------- the letters

def number(n, bits):
    return f"{min(n, (1 << bits) - 1):0{bits}b}"


def floating(n, e, m):
    """n in e bits of exponent and m of mantissa."""
    if n < 1 << m:
        return number(0, e) + number(n, m)
    up = 1
    while n >= 2 << m:
        n, up = n >> 1, up + 1
    if up >= 1 << e:
        return "1" * (e + m)
    return number(up, e) + number(n - (1 << m), m)


def unfloat(v, m):
    e, n = v >> m, v & (1 << m) - 1
    return n if not e else (n + (1 << m)) << (e - 1)


def paid(t):
    return abs(t["made"]) >= UNIT


def cost(t):
    return 10 + 2 * (t["world"] is not None) + 10 * paid(t)


def fit(stops, room):
    """The stops that are sent, and how much was left out to fit them: 0 nothing, 1 only passed through, or more."""
    keep, bits, live, level = [True] * len(stops), sum(map(cost, stops)), len(stops), 0
    while bits > room or live > 63:
        level += 1
        for i, t in enumerate(stops[1:-1], 1):
            if bits <= room and live < 64:
                break
            if keep[i] and (abs(t["made"]) < UNIT << level - 1 if level > 1 else t["world"] is None and not paid(t)):
                keep[i] = False
                bits, live = bits - cost(t), live - 1
    return [t for t, k in zip(stops, keep) if k], level


def pack(log, s, ending=FLYING):
    """The link. `s` has .day, .credit, .xp, .up, .steps (the story's bits), .beacons and .charted."""
    stops, level = fit(log.stops, STOP_BITS - LOAD_BITS * log.loaded)
    out = number(EDITION, 3) + number(log.loaded, 1) + number(level, 4) + number(ending, 3)
    out += number(log.number, 8) + number(log.seed, 16) + number(s.day, 11) + number(s.credit, 16) + number(s.xp, 9)
    out += "".join(number(s.up[k], b) for k, b in UPS) + number(s.steps, 7) + number(s.beacons, 6) + number(s.charted, 8)
    if log.loaded:
        out += number(log.day0, 11) + number(log.credit0, 16)
    out += floating(sum(log.basis), 4, 6)
    out += "".join(number(n < 0, 1) + floating(abs(n), 4, 6) for n in log.total[:5])
    out += "".join(floating(abs(n), 4, 6) for n in log.total[5:])
    out += number(log.count, 8) + number(len(stops), 6)
    for t in stops:
        out += number(t["at"][1] * 16 + t["at"][0], 8) + number(t["world"] is not None, 1)
        if t["world"] is not None:
            out += number(t["world"], 2)
        out += number(paid(t), 1)
        if paid(t):
            out += number(t["what"], 3) + number(t["made"] < 0, 1) + floating(abs(t["made"]) // UNIT, 3, 3)
    out += "0" * (-len(out) % 8)
    data = bytes(int(out[i:i + 8], 2) for i in range(0, len(out), 8))
    data += bytes([(CHECK + sum(data)) & 255])
    assert len(data) <= MOST, len(data)
    bits = "".join(f"{b:08b}" for b in data)
    bits += "0" * (-len(bits) % 6)
    return GAME + "".join(SAFE[int(bits[i:i + 6], 2)] for i in range(0, len(bits), 6))


def read(link):
    """A link's facts, or None if it is not a whole one."""
    if not re.fullmatch(GAME + r"[\w-]+", link):
        return None
    b = "".join(f"{SAFE.index(c):06b}" for c in link[1:])
    data = bytes(int(b[i:i + 8], 2) for i in range(0, len(b) // 8 * 8, 8))
    if len(data) < 30 or (CHECK + sum(data[:-1])) & 255 != data[-1]:
        return None
    b, at = "".join(f"{v:08b}" for v in data[:-1]), 0

    def take(n):
        nonlocal at
        at += n
        return int(b[at - n:at], 2)
    r = dict(edition=take(3), loaded=take(1), left=take(4), ending=ENDINGS[take(3)], number=take(8),
             seed=take(16), day=take(11), credit=take(16), xp=take(9))
    r["up"] = {k: take(n) for k, n in UPS}
    r.update(steps=take(7), beacons=take(6), charted=take(8), day0=1, credit0=GM.CREDIT_START)
    if r["loaded"]:
        r["day0"] = take(11)
        r["credit0"] = take(16)
    r["basis"] = unfloat(take(10), 6)
    r["total"] = [(-1 if take(1) else 1) * unfloat(take(10), 6) for _ in range(5)] + [unfloat(take(10), 6) for _ in range(6)]
    r["count"], r["stops"] = take(8), []
    for _ in range(take(6)):
        q, t = take(8), dict(world=None, what=None, made=0)
        t["at"] = (q & 15, q >> 4)
        if take(1):
            t["world"] = take(2)
        if take(1):
            t["what"] = WHAT[take(3)]
            t["made"] = (-1 if take(1) else 1) * unfloat(take(6), 3) * UNIT
        r["stops"].append(t)
    return r


# ---------------------------------------------------------------- the edition

def edition_data():
    """All the page needs: the galaxy's names and rules, and the game's numbers."""
    return dict(
        syllables=G.SYL, kinds=G.KINDS, stars=G.STARS, centre=G.CONCORD_CENTRE, reach=G.CONCORD_REACH, danger=G.DANGER,
        written=[[*G.parse(c), name, tier, kind, tech, note] for c, name, tier, kind, tech, _, note in G.WRITTEN],
        blind=sorted(G.BLIND), beacons=[[*G.parse(c), int(lit), who] for c, lit, who in G.BEACONS],
        ranks=[[n, x] for n, x in zip(GM.RANKS, GM.RANK_XP)], steps=[[s[0], s[1]] for s in GM.SPINE],
        range=GM.DRIVE_RANGE, credit=GM.CREDIT_START)


def fingerprint(data):
    return hashlib.sha256(json.dumps(data, sort_keys=True).encode()).hexdigest()[:16]


def main():
    if sys.argv[1:] == ["check"]:
        now = fingerprint(edition_data())
        if now != EDITIONS[EDITION]:
            sys.exit(f"The galaxy is not that of edition {EDITION} ({now}). See the top of this file.")
        print(f"the galaxy is that of edition {EDITION}")
    elif len(sys.argv) == 2:
        print(json.dumps(read(sys.argv[1]), indent=1))
    else:
        sys.exit(__doc__.split("\n\n")[1])


if __name__ == "__main__":
    main()
