"""The market's tables, from the model's numbers: python3 tools/market.py OUT.inc

model/market.py is the reference. Every sum in its price that is not a
power of 2 is a table here, worked out by Python's own arithmetic, so the
6507 adds bytes and gets the model's answer, floor division of negative
numbers and all.

- MkSells, MkBuys: a world's kind (0-5) -> the goods it makes and buys, a bit each.
- MkAsk: good * 8 + tech - 1 -> what a world asks before the drift.
- MkPay: good -> what a world pays before the drift.
- MkDrift: good * 32 + (mix & 31) -> the drift, a signed byte.
- MkShort: good * 10 + age -> what a shortage adds on its age-th day.
- MkBase: good -> its base price; MkUnit: good -> the step a trade moves it
  every IMPACT_STEP units (base // 20).
- MkImp0-4: for each good, k (0-56, steps times fade) -> k * base >> 7: what
  an impact of `steps` steps `fade` days from fading moves the price.
- MkStepLo, MkStepHi: the shift register's eight steps at once. Eight steps
  shift the low byte out; what they put back depends on it alone, so the
  state after them is (high byte) ^ MkStep[low byte]. A page each.
"""
import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
from model import galaxy as G          # noqa: E402
from model import market as M          # noqa: E402
from model import rng                  # noqa: E402

assert M.DRIFT * 2 == 32 and M.SHORT_DAYS == 10 and M.SHORT_EPOCH == 12 and M.DRIFT_DAYS == 4
assert M.IMPACT_DAYS == 8 and M.IMPACT_STEP == 4


def row(f, name, vals):
    f.write(f"{name}\n")
    for i in range(0, len(vals), 16):
        f.write("        .byte " + ",".join(f"${v & 0xFF:02X}" for v in vals[i:i + 16]) + "\n")


def main(path):
    kinds = range(6)
    sells = [sum(1 << g for g in M.SELLS[k]) for k in kinds]
    buys = [sum(1 << g for g in M.BUYS[k]) for k in kinds]
    ask = [b * M.ASK // 10 + (8 - t) * b // 40 for b in M.BASE for t in range(1, 9)]
    pay = [b * M.PAY // 10 for b in M.BASE]
    drift = [(i - M.DRIFT) * b // 40 for b in M.BASE for i in range(2 * M.DRIFT)]
    short = [b - a * b // M.SHORT_DAYS for b in M.BASE for a in range(M.SHORT_DAYS)]
    assert all(0 < v < 256 for v in ask + pay + short) and all(-128 <= v < 128 for v in drift)
    eight = []
    for lo in range(256):
        s = lo
        for _ in range(8):
            s = rng.step(s)
        eight.append(s)
    for s in (0x1234, 0xACE1, 0xFFFF):         # the shortcut is the register's own
        t = s
        for _ in range(8):
            t = rng.step(t)
        assert t == (s >> 8) ^ eight[s & 0xFF]
    with open(path, "w") as f:
        f.write("; Made by tools/market.py from model/market.py. Do not edit.\n")
        f.write(f"MK_GOODS = {M.N_GOODS}\n")
        for name, vals in [("MkSells", sells), ("MkBuys", buys), ("MkAsk", ask), ("MkPay", pay),
                           ("MkDrift", drift), ("MkShort", short)]:
            row(f, name, vals)
        row(f, "MkBase", M.BASE)
        row(f, "MkUnit", [b // 20 for b in M.BASE])
        for g, b in enumerate(M.BASE):
            row(f, f"MkImp{g}", [k * b >> 7 for k in range(57)])
        f.write("MkImpLo .byte " + ",".join(f"<MkImp{g}" for g in range(M.N_GOODS)) + "\n")
        f.write("MkImpHi .byte " + ",".join(f">MkImp{g}" for g in range(M.N_GOODS)) + "\n")
        f.write("        ALIGN 256\n")
        row(f, "MkStepLo", [s & 0xFF for s in eight])
        row(f, "MkStepHi", [s >> 8 for s in eight])


if __name__ == "__main__":
    main(sys.argv[1])
