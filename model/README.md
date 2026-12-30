# The model

M1 of the spec: the rules of Long Haul in Python, in whole numbers. It is the
reference. When the ROM and this model differ, one of them has a bug.

```
python3 -m model.sim                    # 500 story games, 100 trader games
python3 -m model.sim --games 100 --traders 20
python3 -m model.sim --trace 42         # one story game, action by action
python3 -m pytest model                 # the tests
```

## Files

| File | What |
| --- | --- |
| `rng.py` | The 16-bit shift register: the galaxy, the mix that makes the world a function of the day, and the coin |
| `galaxy.py` | The 16 by 16 quadrants, their worlds, the 24 written worlds, the blind spot and the beacons |
| `market.py` | Prices, shortages, raiders and job boards, all worked out from the seed, the place and the day |
| `game.py` | The ship, the actions and the turn: jumps, docking, trade, fuel, repairs, upgrades, raider cards, rank, reputation and the spine. Every number to tune is at the top |
| `players.py` | Two test captains. The trader works the markets and the boards; the story captain follows the spine, earning and upgrading until each waypoint is open |
| `diplomat.py` | The bars' rules, as the cartridge has them, and a captain who makes friends there and fits no guns: the strategy guide's third voyage |
| `log.py` | The ship's log: seven groups of four characters, 140 bits, and the game it puts back |
| `sim.py` | Plays many games and reports how they end |
| `test_model.py` | The tests |

## What is in, and what is not yet

In: the generated galaxy and the written worlds over it, charting, jumps and
fuel, docking, the market with drifting prices and shortages, job boards and
deliveries, upgrades, raiders as cards, rank and experience, reputation,
relay beacons and the news delay, the eight-waypoint spine and the ending,
and the log.

Not yet: bars and their cards, the dealer and ORRY, side quests beyond the
boards, the written worlds' own one-off things, the blind spot's reply, and
the two endings' words. Those are M5 and M6.

## Where the numbers stand, 2026-12-13 (Pass 2)

Pass 2 added Drift routes (`LOW HARBOUR` as a Drift yard selling drives and scanners, `SALTMARCH` as the Drift reader alternate for waypoint 5), a real `SCANNER` orbit mechanic, relighting `CINDER` (`A-11`) and early `LANTERN REACH` (`L-6`), soft-gated `waypoint_hint` readings, and Lantern Reach's `-1 day` capped early news.

| Captain, seeds | Ending | Days | Credits |
| --- | --- | --- | --- |
| Story, 500 | FOUND 492, STRANDED 7, DESTROYED 1 | 63 to 270, median 152 | 0 to 3,807, median 877 |
| Trader, 100 (400-day cap) | still flying 100 | 400 to 405 | 14,063 to 38,766, median 25,134 |

## Where the numbers stood, 2026-12-12

The prices now overlap (`ASK`, `PAY` and `DRIFT` in `market.py`), so old news
can lose: in ten trader games about a third of its sales made less than the
goods cost. The price moves as a sale goes, a shortage runs its ten days even
across the 12-day boundary, a board gives one job until it turns over, the log
refuses states no game reaches, and reading a log starts the coin afresh from
the cartridge's frame count.

| Captain, seeds | Ending | Days | Credits |
| --- | --- | --- | --- |
| Story, 500 | FOUND 497, DESTROYED 2, STRANDED 1 | 72 to 241, median 138 | 0 to 4,107, median 812 |
| Trader, 100 (400-day cap) | still flying 100 | 400 to 405 | 15,363 to 38,766, median 25,581 |
| Trader, 10 (2026-12-08) | 30,000 credits by day 458 to 659, median 502 | | |
| Trader, 20 (1,200-day cap, 2026-12-08) | still flying 20 | | 62,472 to 64,970, median 63,876 |

The first two rows are `python3 -m model.sim` on 2026-12-12, after M4 made
the oldest news the first day's.

Of the three lost story games, two were destroyed by raiders near the end,
poorer than before and so less often repaired, and one was stranded without
fuel. A game can be lost; the test captain is
not careful.

## Where the numbers stood, 2026-12-02

The story captain finishes from every seed tried (500 of 500), in 67 to 235
days (median 106).
It arrives a Commander: the spine's experience carries it there, and the last
waypoint's long drive is the gate. That is the M1 measure: the search can be
finished, and a game is about 100 days of play.

The trader, who never follows the story, reaches the 65,000-credit cap inside
400 days from every seed tried (median 64,139). Trading alone is too generous: a
good bought at one world and sold at another pays for the trip several times
over, and there is no pressure to stop. The story captain finishes long before
this matters, so it does not block M1, but the spreads want tuning in M3, when
the port screens are built, and the trader captain is the measure to watch.

| Captain, seeds | Ending | Days | Credits |
| --- | --- | --- | --- |
| Story, 500 | FOUND 500 | 67 to 235, median 106 | 0 to 6,454, median 1,344 |
| Trader, 100 (400-day cap) | still flying 100 | 400 to 405 | 57,006 to 65,000, median 64,139 |

## The order of a turn

Time passes only when the player acts. A jump costs a day and a fuel a
quadrant; on arrival the raiders about may find the ship, and the card stops
the turn until it is answered. Docking costs a day; while docked, trading,
fuel, repairs, upgrades, taking work and the spine's steps are free. Waiting
costs a day. A quadrant's news is the galaxy as it was `delay` days ago: the
distance, or less through the lit relay beacons. The market impacts the ship
makes are the only market state kept; everything else is `mix` of the seed,
the place and the day.

The ROM must draw the coins in the same order or the two drift apart: the
jump's arrival raid, then the card's answer, then the board a port offers.
