"""The market in the ROM against the model: prices.

    python3 tests/test_market.py          (make test)

MkPrice is called straight from the test, for every good, at worlds of
every kind and tech all over the galaxy, on days from 0 to 2,047, and its
price must be the model's (market.price, with no impacts) to the credit.
It must also run in the time its unit is given.
"""
import random

from rig import GAL, SEED, Rom, call, report
from model import market as M

MK_TICKS_CYCLES = 1600                   # the most a price may take, for its unit


def put(lab, w, g, day):
    lab.poke("mk_wid", w.wid & 0xFF)
    lab.poke("mk_wid", w.wid >> 8, 1)
    lab.poke("mk_kind", w.kind if w.kind is not None else 0)
    lab.poke("mk_tech", w.tech)
    lab.poke("mk_g", g)
    lab.poke("mk_day", day & 0xFF)
    lab.poke("mk_day", day >> 8, 1)


def main():
    lab = Rom()
    lab.boot()
    r = []
    worlds = GAL.markets(SEED)
    q = random.Random(3)
    days = [0, 1, 3, 4, 11, 12, 13, 23, 24, 100, 1000, 2047] + [q.randrange(2048) for _ in range(30)]
    bad, n, most = [], 0, 0
    kinds_tech = set()
    for i, w in enumerate(worlds):
        if i % 3 and w.tier == "sea":
            continue
        kinds_tech.add((w.kind, w.tech))
        for g in range(M.N_GOODS):
            for d in days[i % 7::7] + [days[i % 12]]:
                put(lab, w, g, d)
                took = call(lab, "MkPrice", lab.sym["SL_MARKET"])
                most = max(most, took)
                got, want = lab.z("mk_p"), M.price(SEED, w, g, d)
                n += 1
                if got != want:
                    bad.append(f"{w.name} {M.GOODS[g]} day {d}: ROM {got}, model {want}")
    r.append((not bad, f"{n} prices at {len(kinds_tech)} kinds and techs, the model's"
              + ("; " + "; ".join(bad[:5]) if bad else "")))
    short, seen = 0, 0                    # the shortages: every day of some, as the model has them
    for w in worlds[:60]:
        for g in range(M.N_GOODS):
            for d in range(0, 120):
                if M.shortage(SEED, w, g, d):
                    put(lab, w, g, d)
                    call(lab, "MkPrice", lab.sym["SL_MARKET"])
                    seen += 1
                    short += lab.z("mk_p") == M.price(SEED, w, g, d)
    r.append((seen > 50 and short == seen, f"{short} of {seen} days of shortage, the model's"))
    r.append((most <= MK_TICKS_CYCLES, f"a price takes {most} cycles at most (allowed {MK_TICKS_CYCLES})"))
    lab.finish(r)
    report(r)


if __name__ == "__main__":
    main()
