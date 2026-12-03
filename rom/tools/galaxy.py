"""The galaxy's constants for the cartridge, written from the model.

    python3 tools/galaxy.py OUT.inc

Everything here is the model's (../model/galaxy.py, game.py): change the model
and rebuild. The written worlds with their names, the syllables generated
worlds are named from, what each kind of world is called on the screen, and
the danger of each region.
"""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", ".."))
from model import galaxy as G      # noqa: E402
from model import game as GM       # noqa: E402
from model import rng              # noqa: E402

TIER = {"sea": 0, "port": 1, "wild": 2, "edge": 3}
# What the quadrant screen calls each kind (galaxy.KINDS), three letters,
# then a wild world and an edge world
KIND_TEXT = ["FAR", "MIN", "YAR", "CAP", "OUT", "FRE", "WIL", "EDG"]


def main(path):
    seed = rng.START
    home = G.written_world(seed, GM.START)
    out = []
    w = out.append
    w("; Made by tools/galaxy.py from the model. Do not edit.")
    w(f"SEED_LO = ${seed & 0xFF:02X}")
    w(f"SEED_HI = ${seed >> 8:02X}")
    w(f"START_X = {home.pos[0]}              ; {GM.START}")
    w(f"START_Y = {home.pos[1]}")
    w(f"FUEL_MAX = {GM.FUEL_MAX}")
    w(f"JUMP_RANGE = {GM.DRIVE_RANGE[0]}")
    w(f"N_WRITTEN = {len(G.WRITTEN)}")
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
    w("; The written worlds: (x | y << 4), tier, kind + 1 (0: none), tech")
    w("Written")
    for c, name, tier, kind, tech, power, note in G.WRITTEN:
        x, y = G.parse(c)
        w(f"        .byte ${x | y << 4:02X},{TIER[tier]},{kind + 1 if kind is not None else 0},{tech}")
    w("")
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
    w("; Thirty-two syllables of two letters: a generated world's name")
    w("Syl")
    for i in range(0, len(G.SYL), 8):
        w("        .byte \"" + "".join(G.SYL[i:i + 8]) + "\"")
    w("")
    w("; What a kind of world is called, three letters each")
    w("KindTab")
    w("        .byte \"" + "".join(KIND_TEXT) + "\"")
    with open(path, "w") as f:
        f.write("\n".join(out) + "\n")
    print(f"{path}: {len(G.WRITTEN)} written worlds, seed ${seed:04X}, start {GM.START} at "
          f"{G.code(*home.pos)}")


if __name__ == "__main__":
    main(sys.argv[1])
