"""The news's tables for the cartridge, written from the model.

    python3 tools/news.py build/gen/news_tables.inc

How old the news of a quadrant is (game.Game.delay): the distance to the
ship, or through the lit beacons the nearest lit beacon's distance from
there, a day, and the nearest's from the ship; at most MAX_DELAY. The
Concord's four beacons are lit from the start and are never put out (the
log refuses a game without them), so the nearest of those four is a table,
NEAR_TABLE, a nibble a quadrant; the others (Lantern Reach, Cinder) are
measured when the LIT byte says they are lit.

The market overlay (game.Game.heard_market, pays_well) asks every world
with a market for its price as heard: NW_TABLE is each one, in the model's
order, as two bytes: its quadrant, and its index there (bits 0-1), its kind
(bits 2-4) and its tech less 1 (bits 5-7). BUYS_TABLE: what each kind buys.
GOOD_BASE and GOOD_WELL: each good's usual price, and the price above which
it pays well.
"""
import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
from model import galaxy as G      # noqa: E402
from model import game as GM       # noqa: E402
from model import market as M      # noqa: E402
from model import rng              # noqa: E402


def main(path):
    seed = rng.START
    fixed = [G.parse(c) for c, lit, _ in G.BEACONS if lit]
    assert [lit for _, lit, _ in G.BEACONS] == [True] * len(fixed) + [False] * (len(G.BEACONS) - len(fixed))
    near = [min(G.dist((x, y), b) for b in fixed) for y in range(G.H) for x in range(G.W)]
    assert max(near) < 16
    ms = G.markets(seed)
    with open(path, "w") as f:
        w = f.write
        w("; Made by tools/news.py from the model. Do not edit.\n")
        w(f"MAX_DELAY = {GM.MAX_DELAY}\nNEWS_FRESH = {GM.NEWS_FRESH}\n")
        w(f"N_BEACONS = {len(G.BEACONS)}\nBCN_FIXED = {len(fixed)}          ; the first this many are always lit\n")
        w(f"LIT_START = ${(1 << len(fixed)) - 1:02X}\n")
        w(f"NW_N = {len(ms)}\n")
        w(f"N_GOODS = {M.N_GOODS}\n")
        w("        MAC NEAR_TABLE          ; a nibble a quadrant, the low one for an even quadrant\n")
        for i in range(0, 256, 32):
            w("        .byte " + ",".join(f"${near[j] | near[j + 1] << 4:02X}" for j in range(i, i + 32, 2)) + "\n")
        w("        ENDM\n")
        w("        MAC BCN_TABLES          ; the beacons' x, then y\n")
        w("        .byte " + ",".join(str(G.parse(c)[0]) for c, _, _ in G.BEACONS) + "\n")
        w("        .byte " + ",".join(str(G.parse(c)[1]) for c, _, _ in G.BEACONS) + "\n")
        w("        ENDM\n")
        w("        MAC NW_TABLE            ; every world with a market, two bytes: its quadrant; its index, kind, tech\n")
        q = [m.wid >> 2 for m in ms]
        k = [(m.wid & 3) | m.kind << 2 | (m.tech - 1) << 5 for m in ms]
        pairs = [v for qk in zip(q, k) for v in qk]
        for i in range(0, len(pairs), 16):
            w("        .byte " + ",".join(f"${v:02X}" for v in pairs[i:i + 16]) + "\n")
        w("        ENDM\n")
        w("        MAC BUYS_TABLE          ; what each kind of world buys, a bit a good\n")
        w("        .byte " + ",".join(str(sum(1 << g for g in M.BUYS[k])) for k in range(len(M.BUYS))) + "\n")
        w("        ENDM\n")
        w("        MAC GOOD_BASE           ; each good's base (its usual pay)\n")
        w("        .byte " + ",".join(str(b) for b in M.BASE) + "\n")
        w("        ENDM\n")
        w("        MAC GOOD_WELL           ; a margin + 128 this or more pays well (game.Game.pays_well)\n")
        w("        .byte " + ",".join(str(b // 4 + 129) for b in M.BASE) + "\n")
        w("        ENDM\n")


if __name__ == "__main__":
    main(*sys.argv[1:])
