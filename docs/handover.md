# Handover, 2026-12-13

Where Long Haul stands, and what to do next. Written for a fresh session.

## Where it stands

All work is committed and pushed to `main`. The last commits are:

- `110e162`: M4, the news and market overlays.
- `f223d28`: the docs brought up to date.

| Milestone | State |
| --- | --- |
| M0, test ROMs | Done |
| M1, the model | Done. 497 of 500 games finish, median 138 days |
| M2, the galaxy in the ROM | Built and tested. Waiting for Michael to try it |
| M3, worlds and ports | Built, except the moon and the pulsing light in orbit |
| M4, news | Built and tested. Waiting for Michael to try it |
| M5 to M7 | Not started |

The ROM is at `rom/build/longhaul.bin` (32K, 3E). It is not in git. To rebuild it, run `make` in `rom/`.

In Stella:

- F2 starts a game (Fn+F2 on a Mac laptop).
- F1 is SELECT.
- The arrow keys move the cursor, and space is fire.

## What M4 added

On the chart, SELECT steps through four overlays: chart, danger, news and market.

- **News:** white where the news is two days old or less, grey where it is older. The line under the cursor says how old, for example `NEWS H-9 6 DAYS OLD`.
- **Market:** yellow where a world pays well (as last heard) for something in the hold, brown elsewhere. The line under the cursor gives the best good and its price, or says `NO BUYER` or `HOLD EMPTY`.
  - The cartridge works out these prices in the background, one at a time. The overlay lights up 2 to 4 seconds after you choose it.
  - With an empty hold the overlay has nothing to show, so buy goods at a port first.

## Code map for M4

- **`rom/src/news.inc`:** the NDELAY macro, which works out how old a quadrant's news is. It has two copies:
  - `GalDelay` in slice 4, used by the scan;
  - `NwDelay` in slice 11, used by the chart text.
- **`rom/src/chtext.inc`:** slice 11 holds:
  - the chart's words;
  - `NwUnit`, which finds the next price to hear;
  - `NwTab`, the table of every world with a market.
- **`rom/src/chart.inc`:**
  - `ChartWork`'s `.mkt` step calls `NwUnit`, then `MkPrice`, then `NwTake`;
  - `NwFlush` stores each quadrant's best price in RAM bank 3;
  - `MkStart` restarts the work.
- **RAM bank 3:**
  - `LIT` ($FE): the beacons that are lit;
  - `MKP` ($280): each quadrant's best margin + 128, or 0 for no buyer;
  - `MKG` ($380): the good, a nibble per quadrant.
- **`rom/tools/news.py`:** generates the tables in `build/gen/news_tables.inc`.
- **Model:** `game.py` gained `fresh`, `heard_market` and `pays_well`. `seen_day` is never before day 0.
- **Tests:** `rom/tests/test_news.py` checks all of this against the model. It is part of `make test`.

## Constraints to know before changing anything

- **The stack.** The chart room's stack reaches $F2. Never make a FAR call from inside another FAR call. It runs the stack into the room's variables. `MkPrice` is called from slice 0 for this reason.
- **Space is nearly gone:**

  | Place | Free |
  | --- | --- |
  | Fixed slice | 1 byte |
  | Slice 8 | 8 bytes |
  | Slice 11 | 53 bytes |
  | Chart zero page | 4 bytes |
  | Slice 0 | about 540 bytes |
  | Slice 4 | about 440 bytes |

- **Shared zero page.** The market's variables (`mk_*`) share zero page with the chart's text buffer `buf`. The market work runs only while the scan and the text are idle.
- **Time.** Every unit of work must fit inside its `TIME_LEFT` budget, or a frame runs long. Run `make test` after every change: it checks 262 lines a frame and the stack.
- **`ChQuad`** overwrites X.

## Next, in order

1. **Michael tries M2, M3 and M4 in Stella** and from the Harmony cartridge. Anything he wants changed comes first.
2. **Finish M3:** the moon (it needs a test, because the text uses both players and their missiles) and the pulsing light in orbit.
3. **Before M5:** each Concord gate on the story (the scholar at Meridian, the drive at Halcyon Yard) needs a Drift route.
4. **M5, people:** bars, side quests, the robot ORRY and the dealer, raiders as cards (and raiders as heard on the chart), rank and reputation.
5. **M6, the search:**
   - relighting the dark beacons. Lantern Reach brings news a day early, capped to its reach and to one day. This is in the spec but not yet in the model;
   - the waypoints, the blind spot and the endings.
6. **M7:** the log, the sound, the manual, and a real console.

## Working rules

- The model is the reference: build in the ROM what the model does, and test it against the model.
- Commit and push straight to `main`, and only when Michael asks.
- The AI statement lives in `AI-USE.md`, the README, the site and the manual. Nothing goes on screen in the cartridge.
- Keep the docs in step:
  - when the model's numbers change, update `model/README.md`, `README.md`, `SPEC.md` and `site/index.html`;
  - when a milestone moves, update the README, the spec and the site.
