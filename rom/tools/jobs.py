"""The jobs board's tables: every world with a market, in the model's order.

    python3 tools/jobs.py build/gen/jobs_tables.inc

market.board picks a job's destination from G.markets(seed), the worlds with
a market, in quadrant order: those within JOB_REACH quadrants of the board,
and the ((h >> 2) mod how many)th of them. The cartridge's galaxy is one
seed's, so the list is made here from the model, as the chart's ports are.

- JwQ: each world's quadrant, y * 16 + x; JwI its index there (3 for a
  written world). Its wid is JwQ * 4 + JwI. The list is in quadrant order
  (a written world first in its own, as the model lists it).
- JwS0, JwS1, JwS2: its name, as syllables (Syl, three letters at most each);
  JwS2 is $FF with no third. A written world has JwS0 = $80 + its place in
  JwWritten, the written names.
"""
import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
from model import galaxy as G      # noqa: E402
from model import market as M      # noqa: E402
from model import game as GM       # noqa: E402
from model import rng              # noqa: E402


def syllables(name):
    """The syllables of a generated name, as name_from made it."""
    for a in range(32):
        for b in range(32):
            if G.SYL[a] + G.SYL[b] == name:
                return a, b, 0xFF
            for c in range(32):
                if G.SYL[a] + G.SYL[b] + G.SYL[c] == name:
                    return a, b, c
    raise ValueError(name)


def row(f, name, vals, per=16):
    f.write(f"{name}\n")
    for i in range(0, len(vals), per):
        f.write("        .byte " + ",".join(f"${v:02X}" for v in vals[i:i + per]) + "\n")


def main(path):
    seed = rng.START
    ms = G.markets(seed)
    assert [w.wid >> 2 for w in ms] == sorted(w.wid >> 2 for w in ms)   # quadrant order
    written = [w for w in ms if w.wid & 3 == 3]
    s0, s1, s2 = [], [], []
    for w in ms:
        if w.wid & 3 == 3:
            s0.append(0x80 + written.index(w)); s1.append(0); s2.append(0)
        else:
            a, b, c = syllables(w.name)
            s0.append(a); s1.append(b); s2.append(c)
    with open(path, "w") as f:
        f.write("; Made by tools/jobs.py from the model. Do not edit.\n")
        f.write(f"JW_N = {len(ms)}\n")
        f.write(f"JOB_DAYS = {M.JOB_DAYS}\nMAX_JOBS = {GM.MAX_JOBS}\nJOB_REACH = 6\n")
        row(f, "JwQ", [w.wid >> 2 for w in ms])
        row(f, "JwI", [w.wid & 3 for w in ms])
        row(f, "JwS0", s0)
        row(f, "JwS1", s1)
        row(f, "JwS2", s2)
        f.write("JSyl\n")
        for s in G.SYL:
            f.write("        .byte " + ",".join(f"'{ch}" for ch in s) + ",0" * (3 - len(s)) + "\n")
        f.write("JwWritten\n")
        for w in written:
            f.write(f'        .byte {len(w.name)}\n        .byte "{w.name}"\n')
        f.write("JwWOff  .byte " + ",".join(
            str(sum(len(v.name) + 1 for v in written[:i])) for i in range(len(written))) + "\n")


if __name__ == "__main__":
    main(*sys.argv[1:])
