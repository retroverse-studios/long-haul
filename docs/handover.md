# Handover, 2026-12-13

Where Long Haul stands, and what to do next. Written for a fresh session.

## Where it stands

All work up through Pass 2 is committed and pushed to `main`; Pass 3 is built and tested in the working tree. Recent commits:

- `be3acb3`: Pass 1 — 64K 3E upgrade, fixed-slice trimming, `SL_PTEXT` split, M3/M4 fixes, orbit moon and pulsing beacon.
- `d66a2d2`, `b17e681`: Pass 2 — Drift routes, scanner, Cinder & Lantern Reach `-1 day` news, multi-seed RAM banks 4–5.

| Milestone | State |
| --- | --- |
| M0, test ROMs | Done |
| M1, the model | Done. 492 of 500 games finish, median 152 days (with Drift routes, scanner, Cinder, Lantern Reach `-1 day`) |
| M2, the galaxy in the ROM | Built and tested (64K 3E, multi-seed RAM banks 4–5, Title/Options, Bridge, chart signposting) |
| M3, worlds and ports | Built and tested (orbit drift, pulsing light, moon, Low Harbour Drift yard) |
| M4, news | Built and tested (including Lantern Reach `1 DAY AHEAD` and pulsing beacon markers) |
| M5 to M7 | Next (`M5, people` starts next) |

The ROM is at `rom/build/longhaul.bin` (64K, 3E). It is not in git. To rebuild it, run `make` in `rom/`.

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

- **The stack & headroom (after Pass 3):** Cartridge is **64K 3E** (`SLICES = 32`), `KIT_DISPLAY_SWITCH = 1` (live `SCANLINES / FLICKER` toggle synced with left difficulty switch), 6 rooms (`ROOM_CHART = 0`, `ROOM_QUAD = 1`, `ROOM_ORBIT = 2`, `ROOM_PORT = 3`, `ROOM_TITLE = 4`, `ROOM_BRIDGE = 5`), multi-seed galaxy tables in RAM banks 4–5 (`BANK_GAL`, `BANK_NAMES`), and `DISCOVERED` site bits in RAM bank 6 (`BANK_EXT`). Never make a FAR call from inside another FAR call in Chart/Port/Quad.

  | Place | Free |
  | --- | --- |
  | Fixed slice | 30 bytes |
  | Slice 8 (Port) / Slice 12 (`SL_PTEXT`) | 611 / 1155 bytes |
  | Slice 10 (`SL_JOBW` + `CkMarkers`) / Slice 11 (`SL_CHTEXT`) | 1151 / 132 bytes |
  | Slice 13 (`SL_TITLE`) / Slice 14 (`SL_BRIDGE`) | 911 / 751 bytes |
  | Slice 3 (Quad) / Slice 7 (Orbit) | 44 / 64 bytes |
  | Slice 9 (Jobs) / Slice 4 (Galaxy) | 64 / 0 bytes |
  | Slice 0 (Chart) / Slice 5 (Words) / Slice 6 (Market) | 233 / 380 / 204 bytes |
  | Empty slices in 64K | Slice 2 (2K), Slices 15–30 (32K), upper 1K of Slice 1 |
  | Zero page (Chart / Quad / Orbit / Port) | 8 / 5 / 12 / 5 bytes |
  | RAM banks | Bank 3 (`STATE`): 1 byte free; Banks 4–5: multi-seed tables; Bank 6 (`BANK_EXT`): 3 bytes used (`DISCOVERED`); Banks 7–31: empty |

- **Shared zero page.** The market's variables (`mk_*`) share zero page with the chart's text buffer `buf`. The market work runs only while the scan and the text are idle.
- **Time.** Every unit of work must fit inside its `TIME_LEFT` budget, or a frame runs long. Run `make test` after every change: it checks 262 lines a frame and the stack.
- **`ChQuad`** overwrites X.

## Next, in order (revised 2026-12-13 — see `SPEC.md`, "Settled (2026-12-13)")

1. **Pass 1 — Done (2026-12-13):**
   - 64K 3E upgrade (`SLICES = 32`), 8 multiply ZP bytes reclaimed, `cart_fixed.inc` trimmed (129 B free), Port text split into paired slice `SL_PTEXT` (607 B free in `SL_PORT`).
   - Fixed M3/M4 ROM bugs & polish: `TAKEN_P = $FFFF` in `StClear`, `GalBlindQ` before `StCharted` + shimmering Blind Spot static on `M-4..N-5`, `SH_TANK` max fuel on chart, maxed upgrades hidden & unaffordable upgrades marked (`NO CR` / `NOT ENOUGH CREDITS`) in Port, `SCANNING` cue & 1-frame empty-hold fast path on market overlay.
   - Finished M3: orbiting moon (with behind-disc occlusion) and pulsing city/beacon light in `orbit.inc` / `tools/orbit.py`, with full regression tests.
2. **Pass 2 — Done:**
   - Updated `model/` with Drift routes (`LOW HARBOUR` `B-3` as a Drift `YARD` tech 6 selling drives/scanners; `SALTMARCH` `D-13` Drift reader alternate for waypoint 5), `SCANNER` orbit scan mechanic, `CINDER` (`A-11`) & early `LANTERN REACH` (`L-6`) relighting, soft-gated `waypoint_hint` readings, and Lantern Reach's `-1 day` capped early news (29 model tests pass; 492/500 story games finish, median 152 days).
   - Synced ROM for `LOW HARBOUR` (yard + drives/scanners + pulsing orbit) and Lantern Reach `-1 day` / `1 DAY AHEAD` early news (`GalDelay`/`NwDelay` unrolled to 616 cycles max).
   - Built true multi-seed dynamic galaxy tables into RAM banks 4–5 (`BANK_GAL`: `GAL_PORTMAP`, `GAL_NW_N`, `GAL_MKT`; `BANK_NAMES`: `GAL_SYL`), removing all baked `$ACE1` tables from `chart.inc`, `chtext.inc`, and `jobw.inc`, verified across 4 seeds in `test_multiseed.py` (all 8 ROM test suites pass at 262 lines).
3. **Pass 3 — Done:**
   - Enabled `KIT_DISPLAY_SWITCH = 1` with live left-difficulty-switch (`SWCHB` bit 6) `SCANLINES / FLICKER` toggle across all rooms (including `QuadKern` and `OrbitKern`).
   - Built Title & Options/Seed screen (`ROOM_TITLE = 4`, `SL_TITLE = 13`): power-on boot room, `SET OUT` / `RESUME` / `NEW GAME` / `OPTIONS`, 4-digit hex seed editor, random seed roll, canonical `$ACE1` restore, live display toggle, and RESET returning to Title from every room.
   - Built the Bridge / Ship Status screen (`ROOM_BRIDGE = 5`, `SL_BRIDGE = 14`): reachable from Quadrant without docking (`> BRIDGE`), showing day, seed, credits, Concord rank, fuel/max, hull, hold/max, jump range, all 6 upgrades, Concord/Drift rep, cargo units, active job destinations & due days, and ORRY's 1-line lead.
   - Added chart signposting (`CkMarkers` in `SL_JOBW`, cursor tags in `SL_CHTEXT`, `DISCOVERED` 3 bytes in `BANK_EXT`): pulsing markers & line-1 labels for active job destinations (`JOB`), relay beacons (`BCN` on Chart; fast/slow pulse on News overlay), and discovered rumour/story sites (`SITE`).
   - Updated `rig.py` & `test_multiseed.py` and added `test_pass3.py` (all 9 ROM test files pass, every frame 262 lines, 0 bad reads/writes).
4. **M5, people:** bars (with rumours that pin wild-space sites onto the chart), side quests, ORRY and the dealer, raiders as cards (and raiders as heard on the chart), rank and reputation.
5. **M6, the search:** illustrated 96×48 cut scenes for all 8 waypoints and both endings, relighting dark beacons, Lantern Reach's early news, and the Blind Spot.
6. **M7, finish:** Port 2 SaveKey / AtariVox full-state save, dedicated TIA audio slice (`SL_AUDIO`), `MANUAL.md`, `COMPANION-BOOK.md`, `HINT-BOOK.md`, and real console verification.

## Working rules

- The model is the reference: build in the ROM what the model does, and test it against the model.
- Commit and push straight to `main`, and only when Michael asks.
- The AI statement lives in `AI-USE.md`, the README, the site and the manual. Nothing goes on screen in the cartridge.
- Keep the docs in step:
  - when the model's numbers change, update `model/README.md`, `README.md`, `SPEC.md` and `site/index.html`;
  - when a milestone moves, update the README, the spec and the site.
