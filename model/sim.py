"""Play many games with each captain and report how they end.

    python3 -m model.sim                    # 500 story games, 100 trader games
    python3 -m model.sim --games 100 --traders 20
    python3 -m model.sim --days 1500
    python3 -m model.sim --trace 42         # one story game, action by action

M1 is done when the model plays whole games and the measures say the search
can be finished, and how long that takes (spec, "Milestones"). The story
captain follows the spine; the trader plays the open world without it, so
its credits show what trading alone is worth.
"""
import argparse
from collections import Counter

from . import game as GM
from .players import Story, Trader, play


def run(captain, seeds, days):
    endings, lengths, credits, ranks, charted, xp, losses = \
        Counter(), [], [], Counter(), [], [], []
    for seed in seeds:
        g = play(seed, captain, days=days)
        endings[g.over] += 1
        lengths.append(g.day)
        credits.append(g.credit)
        ranks[g.rank] += 1
        charted.append(len(g.charted))
        xp.append(g.xp)
        if captain is Story and g.over != GM.FOUND:
            losses.append((seed, g.over, g.day, sorted(g.flags)))
    return endings, lengths, credits, ranks, charted, xp, losses


def pct(n, d):
    return f"{100 * n / d:.1f}%" if d else "-"


def spread(xs):
    if not xs:
        return "-"
    xs = sorted(xs)
    q = lambda f: xs[min(len(xs) - 1, int(f * len(xs)))]
    return f"min {xs[0]}, 10% {q(.1)}, median {q(.5)}, 90% {q(.9)}, max {xs[-1]}"


def report(label, captain, seeds, days):
    endings, lengths, credits, ranks, charted, xp, losses = run(captain, seeds, days)
    n = len(seeds)
    print(f"{label}: {n} games, {days}-day horizon")
    for e in (GM.FOUND, GM.STRANDED, GM.DESTROYED, None):
        if endings[e]:
            what = "still flying" if e is None else e
            print(f"  {what:13} {endings[e]:5}  {pct(endings[e], n)}")
    print(f"  days          {spread(lengths)}")
    print(f"  credits       {spread(credits)}")
    print(f"  experience    {spread(xp)}")
    print(f"  charted       {spread(charted)} of 256")
    print("  rank          " + ", ".join(f"{GM.RANKS[k]} {ranks[k]}" for k in sorted(ranks)))
    if losses:
        print(f"  first losses  {losses[:8]}")
    print()


def trace(seed, days):
    g = GM.Game(seed)
    p = Story(seed)
    n = 0
    while not g.over and g.day < days and n < 20000:
        a = p.choose(g)
        where = g.docked.name if g.docked else "in space"
        print(f"day {g.day:4}  at {g.pos}  {where:12}  cr {g.credit:5}  "
              f"fuel {g.fuel:2}  {a}")
        g.act(a)
        n += 1
    print(f"end: {g.over} on day {g.day}, {g.credit} credits, "
          f"{GM.RANKS[g.rank]}, flags {sorted(g.flags)}")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--games", type=int, default=500, help="story games")
    ap.add_argument("--traders", type=int, default=100, help="trader games")
    ap.add_argument("--days", type=int, default=1500, help="days a story game may take")
    ap.add_argument("--trader-days", type=int, default=400,
                    help="days a trader plays, since it has no ending")
    ap.add_argument("--trace", type=int, help="print one story game, action by action")
    args = ap.parse_args()
    if args.trace is not None:
        trace(args.trace, args.days)
        return
    report("story captain", Story, range(1, args.games + 1), args.days)
    if args.traders:
        report("trader captain", Trader, range(1, args.traders + 1), args.trader_days)


if __name__ == "__main__":
    main()
