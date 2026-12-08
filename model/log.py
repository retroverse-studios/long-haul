"""The ship's log: a password of letters, for a cartridge on a console (decisions 3).

Docked, with no work aboard and an empty hold, the log gives 7 groups of 4
characters. Each character holds 5 bits: the 26 letters and the digits 2 to
7, so no 0 or 1 to mistake for O or I. 140 bits, of which LAYOUT uses 136,
the rest 0.

The world is a function of the seed and the day (decisions 1), so the
galaxy, its prices, its raiders and its job boards come back exactly as
they were. What is lost: the markets the ship has sold into lately
(impacts), and which quadrants outside the Concord's were charted, kept
only as the 16 regions of 4 by 4 that had any charted (restored whole).
The hold is not kept, which is why it must be empty.
"""
from . import galaxy as G
from . import game as GM
from . import market as M
from . import rng

GROUPS, GROUP_LEN, CHAR_BITS = 7, 4, 5
GROUP_BITS = GROUP_LEN * CHAR_BITS
ALPHABET = "ABCDEFGHIJKLMNOPQRSTUVWXYZ234567"
XP_MAX = 511

# (field, bits), in order
LAYOUT = [("seed", 16), ("pos", 8), ("slot", 2), ("day", 11), ("credit", 13),
          ("fuel", 5), ("hull", 5),
          ("tank", 1), ("hold", 1), ("shield", 2), ("gun", 2), ("drive", 2), ("scanner", 1),
          ("flags", 24), ("xp", 9), ("rep_c", 2), ("rep_d", 2), ("regions", 16),
          ("beacons", 6), ("check", 8)]
TOTAL = sum(n for _, n in LAYOUT)
assert TOTAL <= GROUPS * GROUP_BITS, TOTAL


def can_log(g):
    return (not g.over and g.card is None and g.docked is not None and not g.jobs
            and not any(g.goods))


def fields(g):
    w = g.docked
    regions = 0
    for (x, y) in g.charted:
        if G.region((x, y)) != "concord":
            regions |= 1 << ((y // 4) * 4 + x // 4)
    beacons = sum(1 << i for i, (c, _, _) in enumerate(G.BEACONS) if G.parse(c) in g.lit)
    v = {"seed": g.seed, "pos": g.pos[1] * G.W + g.pos[0],
         "slot": g.quad().worlds.index(w), "day": min(g.day, 2047),
         "credit": g.credit // 10, "fuel": g.fuel, "hull": max(0, g.hull),
         "flags": sum(1 << i for i, f in enumerate(GM.STORY_FLAGS) if f in g.flags),
         "xp": min(g.xp, XP_MAX), "rep_c": g.rep["concord"], "rep_d": g.rep["drift"],
         "regions": regions, "beacons": beacons}
    for k in ("tank", "hold", "shield", "gun", "drive", "scanner"):
        v[k] = g.up[k]
    return v


def pack(v):
    bits = 0
    for name, n in LAYOUT:
        x = v.get(name, 0)
        assert 0 <= x < 1 << n, (name, x)
        bits = bits << n | x
    bits <<= GROUPS * GROUP_BITS - TOTAL
    return bits


def check_of(bits):
    """Everything but the check, a byte at a time, through c = rotl(c) ^ byte."""
    without = bits & ~(0xFF << (GROUPS * GROUP_BITS - TOTAL))
    c = 0
    for i in range((GROUPS * GROUP_BITS + 7) // 8):
        byte = (without >> (8 * i)) & 0xFF
        c = ((c << 1) | (c >> 7)) & 0xFF
        c ^= byte
    return c


def unpack(bits):
    v = {}
    bits >>= GROUPS * GROUP_BITS - TOTAL
    for name, n in reversed(LAYOUT):
        v[name] = bits & ((1 << n) - 1)
        bits >>= n
    return v


def code(g):
    """The log as 7 groups of 4 characters."""
    return encode(fields(g))


def encode(v):
    v = dict(v, check=0)
    bits = pack(v)
    bits |= check_of(bits) << (GROUPS * GROUP_BITS - TOTAL)
    groups = []
    for i in range(GROUPS):
        shift = GROUP_BITS * (GROUPS - 1 - i)
        n = (bits >> shift) & ((1 << GROUP_BITS) - 1)
        groups.append("".join(ALPHABET[n >> CHAR_BITS * (GROUP_LEN - 1 - j) & 31]
                              for j in range(GROUP_LEN)))
    return " ".join(groups)


def read(text):
    """The fields, or None if the code is not one the log could have made."""
    groups = text.split()
    if len(groups) != GROUPS or any(len(x) != GROUP_LEN for x in groups):
        return None
    bits = 0
    for ch in "".join(groups):
        if ch not in ALPHABET:
            return None
        bits = bits << CHAR_BITS | ALPHABET.index(ch)
    if bits & ((1 << GROUPS * GROUP_BITS - TOTAL) - 1):
        return None
    v = unpack(bits)
    if v["check"] != check_of(bits):
        return None
    if not possible(v):
        return None
    return v


def possible(v):
    """Could a game have reached this? A code that passes its check but not
    this was keyed wrong or made up: the cartridge must not read past its
    tables on it."""
    pos = (v["pos"] % G.W, v["pos"] // G.W)
    if pos in G.BLIND or v["day"] == 0:
        return False
    if v["drive"] >= len(GM.DRIVE_RANGE) or any(v[k] > GM.UPGRADE_MAX[k] for k in GM.UPGRADE_MAX):
        return False
    if v["credit"] * 10 > GM.CREDIT_MAX or v["hull"] == 0 or v["hull"] > GM.HULL_MAX:
        return False
    if v["fuel"] > GM.FUEL_MAX + GM.TANK_UP * v["tank"]:
        return False
    if v["flags"] & (v["flags"] + 1):            # the spine is walked in order
        return False
    if v["flags"] >= 1 << len(GM.STORY_FLAGS):
        return False
    for i, (_, lit, _) in enumerate(G.BEACONS):
        if lit and not v["beacons"] >> i & 1:   # the Concord's are lit from the start
            return False
    if v["beacons"] >= 1 << len(G.BEACONS):
        return False
    worlds = G.quadrant(v["seed"] or rng.START, pos).worlds
    return v["slot"] < len(worlds) and worlds[v["slot"]].market


def restore(text, noise=0):
    """The game the code keeps. noise starts the coin: the cartridge gives
    the frame count when the code is accepted, so reading the same code
    twice does not deal the same raids and fights again."""
    v = read(text)
    if v is None:
        return None
    g = GM.Game(v["seed"], noise=noise)
    pos = (v["pos"] % G.W, v["pos"] // G.W)
    worlds = G.quadrant(g.seed, pos).worlds
    g.pos, g.docked = pos, worlds[v["slot"]]
    g.day, g.credit, g.fuel, g.hull = v["day"], v["credit"] * 10, v["fuel"], v["hull"]
    for k in ("tank", "hold", "shield", "gun", "drive", "scanner"):
        g.up[k] = v[k]
    g.flags = {f for i, f in enumerate(GM.STORY_FLAGS) if v["flags"] >> i & 1}
    g.xp = v["xp"]
    g.rep = {"concord": v["rep_c"], "drift": v["rep_d"]}
    g.lit = {G.parse(c) for i, (c, _, _) in enumerate(G.BEACONS) if v["beacons"] >> i & 1}
    for y in range(G.H):
        for x in range(G.W):
            if v["regions"] >> ((y // 4) * 4 + x // 4) & 1 and (x, y) not in G.BLIND:
                g.charted.add((x, y))
    return g
