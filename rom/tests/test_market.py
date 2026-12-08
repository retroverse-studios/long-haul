"""The market in the ROM against the model: prices.

    python3 tests/test_market.py          (make test)

MkPrice is called straight from the test, for every good, at worlds of
every kind and tech all over the galaxy, on days from 0 to 2,047, and its
price must be the model's (market.price, with no impacts) to the credit.
It must also run in the time its unit is given. Then the ship's own trades
(IMPACTS in RAM bank 3) moving the price, and MkTrade's totals, both the
model's.
"""
import random

from rig import GAL, SEED, Rom, call, report
from model import market as M

MK_TICKS_CYCLES = 2300                   # the most a price may take: a unit of its own, with
                                         # the ship's trades in it (36 ticks)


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

    bank = lab.m.e3ram[lab.sym["STATE"]]  # the ship's trades: 8 at random, at a few worlds
    base = lab.sym["IMPACTS"]
    few = [w for w in worlds if w.kind is not None][:6]
    bad, n, moved, most = [], 0, 0, 0
    for k in range(300):
        imps = []
        for _ in range(8):
            w, g = q.choice(few), q.randrange(M.N_GOODS)
            if not any(M.trades(w, g)):
                continue
            imps.append((w.wid, g, q.choice([1, -1]) * q.randrange(1, 31), 200 + q.randrange(12)))
        for i in range(8):
            wid, g, n_, when = imps[i] if i < len(imps) else (0, 0, 0, 0)
            bank[base + 6 * i:base + 6 * i + 6] = bytes([wid & 0xFF, wid >> 8, g, n_ & 0xFF, when & 0xFF, when >> 8])
        for w in few:
            for g in range(M.N_GOODS):
                d = 200 + q.randrange(12)
                put(lab, w, g, d)
                most = max(most, call(lab, "MkPrice", lab.sym["SL_MARKET"]))
                got, want = lab.z("mk_p"), M.price(SEED, w, g, d, imps)
                n += 1
                moved += want != M.price(SEED, w, g, d)
                if got != want:
                    bad.append(f"{w.name} {M.GOODS[g]} day {d}: ROM {got}, model {want}")
    bank[base:base + 48] = bytes(48)
    r.append((not bad and moved > 100, f"{n} prices with the ship's trades, {moved} of them moved, the model's"
              + ("; " + "; ".join(bad[:5]) if bad else "")))
    r.append((most <= MK_TICKS_CYCLES, f"with 8 trades, a price takes {most} cycles at most (allowed {MK_TICKS_CYCLES})"))

    bad, n = [], 0                        # what a trade fetches or costs, all told
    for k in range(400):
        w, g = q.choice(few), q.randrange(M.N_GOODS)
        if not any(M.trades(w, g)):
            continue
        d, units, selling = q.randrange(2048), q.randrange(0, 31), q.random() < 0.5
        put(lab, w, g, d)
        call(lab, "MkPrice", lab.sym["SL_MARKET"])
        want = M.trade(SEED, w, g, units, d, selling=selling)
        lab.poke("mk_e", 0xFF)
        lab.poke("mk_e", 0xFF, 1)
        call(lab, "MkTrade", lab.sym["SL_MARKET"], a=units, x=0 if selling else 1)
        got = lab.z("mk_d") | lab.z("mk_d", 1) << 8
        n += 1
        if got != want or lab.z("mk_r") != units:
            bad.append(f"{units} {M.GOODS[g]} {'sold' if selling else 'bought'}: ROM {got} ({lab.z('mk_r')}), model {want}")
        if not selling and units > 1:     # with less money: as many as the credits cover
            cash = q.randrange(1, want)
            fit = max(u for u in range(units + 1) if M.trade(SEED, w, g, u, d, selling=False) <= cash)
            put(lab, w, g, d)
            call(lab, "MkPrice", lab.sym["SL_MARKET"])
            lab.poke("mk_e", cash & 0xFF)
            lab.poke("mk_e", cash >> 8, 1)
            call(lab, "MkTrade", lab.sym["SL_MARKET"], a=units, x=1)
            if lab.z("mk_r") != fit:
                bad.append(f"{units} {M.GOODS[g]} with {cash}: ROM {lab.z('mk_r')} units, model {fit}")
    r.append((not bad, f"{n} trades, what they fetch or cost and how far the credits go, the model's"
              + ("; " + "; ".join(bad[:5]) if bad else "")))
    lab.finish(r)
    report(r)


if __name__ == "__main__":
    main()
