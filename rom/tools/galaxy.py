"""The galaxy's constants for the cartridge, written from the model.

    python3 tools/galaxy.py CONST.inc TEXT.inc

Everything here is the model's (../model/galaxy.py, game.py): change the model
and rebuild. Two files, for two slices:

- CONST.inc, for the galaxy's slice (SL_RULES): the constants, the danger of
  each region, the written worlds' table, and each syllable's length (the
  decode applies the model's eight-letter limit).
- TEXT.inc, for the words' slice (SL_TEXT): the written worlds' names, the
  syllables' letters and what each kind of world is called. The text
  routines read these with their own slice in the window, so they must be
  in it.
"""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", ".."))
from model import galaxy as G      # noqa: E402
from model import game as GM       # noqa: E402
from model import market as M      # noqa: E402
from model import rng              # noqa: E402

TIER = {"sea": 0, "port": 1, "wild": 2, "edge": 3}
# What the quadrant screen calls each kind (galaxy.KINDS), three letters,
# then a wild world and an edge world
KIND_TEXT = ["FAR", "MIN", "YAR", "CAP", "OUT", "FRE", "WIL", "EDG"]


def Game_rep():
    g = GM.Game(rng.START)
    return g.rep["concord"], g.rep["drift"]


def const(seed, home):
    out = []
    w = out.append
    w("; Made by tools/galaxy.py from the model. Do not edit.")
    w(f"SEED_LO = ${seed & 0xFF:02X}")
    w(f"SEED_HI = ${seed >> 8:02X}")
    w(f"RNG_START_LO = ${rng.START & 0xFF:02X}      ; mix's start, and the register's if the seed is 0")
    w(f"RNG_START_HI = ${rng.START >> 8:02X}")
    w(f"START_X = {home.pos[0]}              ; {GM.START}")
    w(f"START_Y = {home.pos[1]}")
    w(f"FUEL_MAX = {GM.FUEL_MAX}")
    w(f"JUMP_RANGE = {GM.DRIVE_RANGE[0]}")
    for i, r in enumerate(GM.DRIVE_RANGE):
        w(f"DRIVE_RANGE_{i} = {r}")
    w(f"CREDIT_START = {GM.CREDIT_START}")
    w(f"CREDIT_MAX = {GM.CREDIT_MAX}")
    w(f"HULL_MAX = {GM.HULL_MAX}")
    w(f"HOLD_MAX = {GM.HOLD_MAX}")
    w(f"HOLD_UP = {GM.HOLD_UP}")
    w(f"TANK_UP = {GM.TANK_UP}")
    w(f"REPAIR_PRICE = {GM.REPAIR_PRICE}")
    for i, p in enumerate(M.FUEL_PRICE):
        w(f"FUEL_PRICE_{i + 1} = {p}")
    for what in ("tank", "hold", "shield", "gun", "drive", "scanner"):
        w(f"UP_{what.upper()}_COST = {GM.UPGRADES[what][0]}")
        w(f"UP_{what.upper()}_MAX = {GM.UPGRADE_MAX[what]}")
    w(f"REP_C_START = {Game_rep()[0]}")
    w(f"REP_D_START = {Game_rep()[1]}")
    w(f"N_WRITTEN = {len(G.WRITTEN)}")
    w(f"WRITTEN_HALCYON = {[e[1] for e in G.WRITTEN].index('HALCYON YARD')}   ; Concord drive/scanner yard")
    w(f"WRITTEN_LOWHARB = {[e[1] for e in G.WRITTEN].index('LOW HARBOUR')}   ; Drift drive/scanner yard")
    w(f"NAME_MAX = 8                    ; galaxy.name_from: letters at most")
    w(f"CONCORD_X = {G.CONCORD_CENTRE[0]}")
    w(f"CONCORD_Y = {G.CONCORD_CENTRE[1]}")
    w(f"CONCORD_REACH = {G.CONCORD_REACH}")
    w("")
    w("; The danger of each region by the register's two bits (galaxy.DANGER)")
    w("DangerConcord")
    w("        .byte " + ",".join(str(v) for v in G.DANGER["concord"]))
    w("DangerDrift")
    w("        .byte " + ",".join(str(v) for v in G.DANGER["drift"]))
    w("")
    bx = sorted({x for x, y in G.BLIND})
    by = sorted({y for x, y in G.BLIND})
    w(f"BLIND_X = {bx[0]}              ; the blind spot, {G.code(min(bx), min(by))} to {G.code(max(bx), max(by))}")
    w(f"BLIND_Y = {by[0]}")
    w(f"BLIND_W = {len(bx)}")
    w(f"BLIND_H = {len(by)}")
    w("")
    w("; The written worlds, four bytes each: (x | y << 4), tier, kind + 1 (0: none), tech")
    w("Written")
    for c, name, tier, kind, tech, power, note in G.WRITTEN:
        x, y = G.parse(c)
        w(f"        .byte ${x | y << 4:02X},{TIER[tier]},{kind + 1 if kind is not None else 0},{tech}"
          f"      ; {c} {name}")
    w("")
    w("; Each quadrant's written world, by y * 16 + x: 0 none, 1 a port (danger 0),")
    w("; 2 a wild or edge world (danger 1 at least), 3 the blind spot (danger 0)")
    w("QTier")
    tiers = []
    for q in range(256):
        p = (q & 15, q >> 4)
        wr = G.WRITTEN_AT.get(p)
        tiers.append(3 if p in G.BLIND else 0 if wr is None else 1 if wr[2] == "port" else 2)
    for i in range(0, 256, 16):
        w("        .byte " + ",".join(str(t) for t in tiers[i:i + 16]) + f"      ; row {i // 16 + 1}")
    w("")
    w("; Each syllable's length (galaxy.SYL), for the eight-letter limit")
    w("SylLen")
    w("        .byte " + ",".join(str(len(s)) for s in G.SYL))
    w("")
    w("; The 24 written worlds' quadrants (for chart signposting in SL_CHTEXT)")
    w("        MAC WRITTEN_QUADS")
    qs = [f"${G.parse(c)[0] | (G.parse(c)[1] << 4):02X}" for c, *_ in G.WRITTEN]
    w("        .byte " + ",".join(qs[:12]))
    w("        .byte " + ",".join(qs[12:]))
    w("        ENDM")
    return out


def text():
    out = []
    w = out.append
    w("; Made by tools/galaxy.py from the model. Do not edit.")
    w("; Their names, a length byte first; then where each starts")
    w("Names")
    for c, name, tier, kind, tech, power, note in G.WRITTEN:
        w(f"        .byte {len(name)}")
        w(f"        .byte \"{name}\"")
    w("WnOff")
    for i, (c, name, tier, kind, tech, power, note) in enumerate(G.WRITTEN):
        w(f"        .byte Wn{i} - Names" + ("   ; " + name if i == 0 else ""))
    for i, (c, name, tier, kind, tech, power, note) in enumerate(G.WRITTEN):
        w(f"Wn{i} = Names + {sum(len(n) + 1 for _, n, *_ in G.WRITTEN[:i])}")
    w("")
    w("; The thirty-two syllables of a generated world's name (galaxy.SYL), three")
    w("; bytes each: two or three letters, then 0 if only two")
    w("Syl")
    assert all(2 <= len(s) <= 3 for s in G.SYL) and len(G.SYL) == 32
    for s in G.SYL:
        w(f"        .byte \"{s}\"" + (",0" if len(s) == 2 else ""))
    w("")
    w("; What a kind of world is called, three letters each")
    w("KindTab")
    w("        .byte \"" + "".join(KIND_TEXT) + "\"")
    return out


def main(cpath, tpath):
    seed = rng.START
    home = G.written_world(seed, GM.START)
    with open(cpath, "w") as f:
        f.write("\n".join(const(seed, home)) + "\n")
    with open(tpath, "w") as f:
        f.write("\n".join(text()) + "\n")
    print(f"{cpath}, {tpath}: {len(G.WRITTEN)} written worlds, seed ${seed:04X}, start {GM.START} at "
          f"{G.code(*home.pos)}")


if __name__ == "__main__":
    main(sys.argv[1], sys.argv[2])
