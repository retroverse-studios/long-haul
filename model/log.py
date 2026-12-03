"""The ship's log: a password of digits, for a cartridge on a console (decisions 3).

Docked, with no work aboard, the log gives 13 groups of 4 digits. Each
group holds 13 bits (4 digits reach 9,999; 13 bits are 8,191), which the
6507 turns into digits a group at a time; a group over 8,191 is refused.
169 bits, of which LAYOUT uses 160, the rest 0.

The world is a function of the seed and the day (decisions 1), so the
galaxy, its prices, its raiders and its job boards come back exactly as
they were. What is lost: the markets the ship has sold into lately
(impacts), and which quadrants outside the Concord's were charted, kept
only as the 16 regions of 4 by 4 that had any charted (restored whole).
"""
from . import galaxy as G
from . import game as GM
from . import market as M

GROUPS, GROUP_BITS = 13, 13
XP_MAX = 511

# (field, bits), in order
LAYOUT = [("seed", 16), ("pos", 8), ("slot", 2), ("day", 10), ("credit", 13),
          ("fuel", 5), ("hull", 5)] + [(f"g{i}", 5) for i in range(M.N_GOODS)] + [
          ("tank", 1), ("hold", 1), ("shield", 2), ("gun", 2), ("drive", 2), ("scanner", 1),
          ("flags", 24), ("xp", 9), ("rep_c", 2), ("rep_d", 2), ("regions", 16),
          ("beacons", 6), ("check", 8)]
TOTAL = sum(n for _, n in LAYOUT)
assert TOTAL <= GROUPS * GROUP_BITS, TOTAL


def can_log(g):
    return not g.over and g.card is None and g.docked is not None and not g.jobs


def fields(g):
    w = g.docked
    regions = 0
    for (x, y) in g.charted:
        if G.region((x, y)) != "concord":
            regions |= 1 << ((y // 4) * 4 + x // 4)
    beacons = sum(1 << i for i, (c, _, _) in enumerate(G.BEACONS) if G.parse(c) in g.lit)
    v = {"seed": g.seed, "pos": g.pos[1] * G.W + g.pos[0],
         "slot": g.quad().worlds.index(w), "day": min(g.day, 1023),
         "credit": g.credit // 10, "fuel": g.fuel, "hull": max(0, g.hull),
         "flags": sum(1 << i for i, f in enumerate(GM.STORY_FLAGS) if f in g.flags),
         "xp": min(g.xp, XP_MAX), "rep_c": g.rep["concord"], "rep_d": g.rep["drift"],
         "regions": regions, "beacons": beacons}
    for i in range(M.N_GOODS):
        v[f"g{i}"] = g.goods[i]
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
    """The log as 13 groups of 4 digits."""
    v = fields(g)
    v["check"] = 0
    bits = pack(v)
    bits |= check_of(bits) << (GROUPS * GROUP_BITS - TOTAL)
    groups = []
    for i in range(GROUPS):
        shift = GROUP_BITS * (GROUPS - 1 - i)
        groups.append(f"{(bits >> shift) & 0x1FFF:04d}")
    return " ".join(groups)


def read(text):
    """The fields, or None if the code is not one the log could have made."""
    groups = text.split()
    if len(groups) != GROUPS or any(len(x) != 4 or not x.isdigit() for x in groups):
        return None
    bits = 0
    for x in groups:
        n = int(x)
        if n > 0x1FFF:
            return None
        bits = bits << GROUP_BITS | n
    v = unpack(bits)
    if v["check"] != check_of(bits):
        return None
    if v["pos"] >= G.W * G.H or v["fuel"] > GM.FUEL_MAX + GM.TANK_UP or v["hull"] > GM.HULL_MAX:
        return None
    return v


def restore(text):
    v = read(text)
    if v is None:
        return None
    g = GM.Game(v["seed"])
    pos = (v["pos"] % G.W, v["pos"] // G.W)
    worlds = G.quadrant(g.seed, pos).worlds
    if v["slot"] >= len(worlds):
        return None
    g.pos, g.docked = pos, worlds[v["slot"]]
    g.day, g.credit, g.fuel, g.hull = v["day"], v["credit"] * 10, v["fuel"], v["hull"]
    g.goods = [v[f"g{i}"] for i in range(M.N_GOODS)]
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
