# Handover, 2026-12-13

Where Long Haul stands, and what to do next. Written for a fresh session.

## Where it stands

All work is committed and pushed to `main`. What came after M7 is in item 7 below. M7 (TIA audio, Port 2 SaveKey, illustrated Title screen, 11 wild-site rewards, Emergency Tow, `test_m7.py`, Companion Pack, Strategy Guide, `MAKING-OF.md`, and refreshed `trailerwright` trailer) came before it. Recent commits:

- `be3acb3`: Pass 1 — 64K 3E upgrade, fixed-slice trimming, `SL_PTEXT` split, M3/M4 fixes, orbit moon and pulsing beacon.
- `d66a2d2`, `b17e681`: Pass 2 — Drift routes, scanner, Cinder & Lantern Reach `-1 day` news, multi-seed RAM banks 4–5.
- `37bd6b4`: Pass 3 — Title/Options/Seed, live Scanlines/Flicker switch, Bridge, and chart signposting.
- `1f4af4d`: M5 & M6 — 4-scene Port Hub, Orbit `SCAN`, illustrated `ROOM_CARD` encounters, 5 animated Cut Scenes, dark beacons, both endings, and `JOURNAL.md`.

| Milestone | State |
| --- | --- |
| M0, test ROMs | Done |
| M1, the model | Done. 492 of 500 games finish, median 152 days (with Drift routes, scanner, Cinder, Lantern Reach `-1 day`) |
| M2, the galaxy in the ROM | Built and tested (64K 3E, multi-seed RAM banks 4–5, Title/Options, Bridge, chart signposting) |
| M3, worlds and ports | Built and tested (orbit drift, pulsing light, moon, Low Harbour Drift yard) |
| M4, news | Built and tested (including Lantern Reach `1 DAY AHEAD` and pulsing beacon markers) |
| M5, people & cards | Built and tested (4-scene Port Hub, Orbit `SCAN`, illustrated `ROOM_CARD` raiders, rumours, story contacts & bar confrontations) |
| M6, the search | Built and tested (5 animated 96×48 cut scenes, dark beacon relighting with radius-2 charting, all 8 waypoints, Blind Spot unsealing, SEAL & OPEN endings + summary) |
| M7, finish | Built and tested (60 Hz TIA audio `SL_AUDIO`, Port 2 SaveKey `$3100..$317F` `SL_SAVE`, 96×40 illustrated Title `SL_TPIC`, 11 wild-site rewards, Emergency Tow, 12/12 ROM tests pass at 262 lines, Companion Pack + Strategy Guide + refreshed trailer; real hardware playtest next) |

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

- **The stack & headroom (2026-12-30, after the report):** Cartridge is **64K 3E** (`SLICES = 32`), 11 rooms (`ROOM_CHART = 0`, `ROOM_QUAD = 1`, `ROOM_ORBIT = 2`, `ROOM_PORT = 3`, `ROOM_TITLE = 4`, `ROOM_BRIDGE = 5`, `ROOM_CARD = 6`, `ROOM_SCENE = 7`, `ROOM_RINGS = 8`, `ROOM_HOW = 9`, `ROOM_CODE = 10`), multi-seed galaxy tables in RAM banks 4–5 (`BANK_GAL`, `BANK_NAMES`), and M5–M7 extended state + SaveKey staging buffer in RAM bank 6 (`BANK_EXT`). Never make a FAR call from inside another FAR call in Chart/Port/Quad.

  | Place | Free |
  | --- | --- |
  | Fixed slice | 1 byte |
  | 0 chart / 1 its kernel / 2 the jump | 1 / 182 / 965 bytes |
  | 3 quadrant / 4 galaxy / 5 words / 6 market | 244 / 0 / 314 / 204 bytes |
  | 7 orbit / 8 port / 9 jobs / 10 market worlds | 76 / 222 / 128 / 1126 bytes |
  | 11 the chart's words / 12 the port's words | 26 / 1029 bytes |
  | 13 title / 14 bridge / 15, 16 port pictures | 133 / 374 / 251, 281 bytes |
  | 17 card / 18 its pictures / 19 its words | 15 / 12 / 94 bytes |
  | 20 scene / 21, 22 its pictures / 23 its words | 185 / 94, 141 / 444 bytes |
  | 24 audio / 25 SaveKey / 26 title pictures / 27 how to play | 1384 / 1093 / 1115 / 258 bytes |
  | 28 the ledger and packing / 29 the code's page / 30 its message | the build prints these too |
  | Zero page (Chart / Quad / Orbit / Port) | 8 / 5 / 12 / 3 bytes |
  | RAM banks | Bank 3 (`STATE`): 1 byte free; Banks 4–5: multi-seed tables; Bank 6 (`BANK_EXT`): `$000..$03F` + `$100..$17F` used; Banks 7 and 8: the ledger; Bank 9: the code; Banks 10–31: empty |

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
4. **M5, people & cards — Done (2026-12-22):**
   - Reshaped `ROOM_PORT` into a 4-place Station Hub (`CONCOURSE`, `EXCHANGE`, `SERVICES`/`YARD`, `BAR`) with four distinct 96×64 pictures and animated lights in `SL_PICS1`/`SL_PICS2` (including a diegetic Concourse relay beacon and `SELECT` shortcut straight to Chart).
   - Added Orbit `SCAN` (`orbit.inc`) at 0 days cost: shows live port prices with the Scanner upgrade (preserving `orbit_zp` via `BANK_EXT`), or ORRY wild-space waypoint clues and site discovery.
   - Built illustrated 96×48 Card Room (`ROOM_CARD = 6`, `SL_CARD`, `SL_CPICS`, `SL_CTEXT`): bit-exact Raiders on jump arrival (`M.raiders`, `SH_COIN`, `RAID_FIND`, `PAY`/`FIGHT`, Drift rep 3 immunity, `SHIP DESTROYED`), Bar Rumours (30 CR pinning undiscovered wild sites onto the Chart), written-port story contacts (Kestrel Dealer, Ninefold witness, Meridian Concord Scholar, Saltmarch Drift Reader), and dynamic bar confrontations (Drift standoff, Concord marshal check, spacer's dice wager, salvage pilot — 1/port/day).
   - Updated `rig.py` & `test_port.py` and added `test_m5.py` (all 10 ROM test files pass at 262 lines, 0 bad reads/writes).
5. **M6, the search — Done (2026-12-29):**
   - Built illustrated Cut Scene Theater (`ROOM_SCENE = 7`, `SL_SCENE`, `SL_SPICS1`, `SL_SPICS2`, `SL_STEXT`) with 5 animated 96×48 scenes (`Wreck`, `Beacon`, `Edge`, `Seal`, `Open`).
   - Wired dark beacon relighting (`CINDER A-11`, early & story `LANTERN REACH L-6`, 1 row/unit radius-2 charting) and wild/edge story waypoints (`MARROW E-2`, `LAST LIGHT N-6`, `THRESHOLD L-3`) into Orbit `SCAN`.
   - Unsealed Blind Spot (`M-4..N-5` reads `OPEN` when `SH_FLAGS & $40` is set), leading into the Blind Spot choice (`SEAL` vs `OPEN`) and ending voyage summary (`DAYS`, `CR`, `RANK`, `$SEED`, `MAP`, `BCN`).
   - Added `test_m6.py` (all 11 ROM test files pass at 262 lines, 0 bad reads/writes) and created root `JOURNAL.md` matching the RetroVerse Studios convention.
6. **M7, finish — Done (2026-12-30):**
   - Added 11 one-time wild-site discovery rewards (`EXT_VISITED`, `SC_WILD_SITE`, `ScWildRow` in `SL_SPICS2`) and Concord Emergency Tow / Stranded handling (`SC_TOW`, `SC_STRANDED`) when hitting 0 fuel in a portless quadrant.
   - Built pure 60 Hz 2-channel TIA sound slice (`SL_AUDIO = 24`): warp hum across jump phases, quiet Title cosmic ostinato, docking/trade/beacon/ORRY/raider/save/ending SFX, and global `EXT_MUTE` toggle.
   - Built Port 2 SaveKey / AtariVox 24LC256 I2C driver (`SL_SAVE = 25`, EEPROM `$3100..$317F`, 128-byte `"LH1!"` + rotl-xor checksum), `SAVE` on Bridge, `LOAD GAME` on Title, and `newgame = $FE` multi-seed `BANK_GAL`/`BANK_NAMES` rebuild on load.
   - Built illustrated 96×40 Title Screen banner (`tools/title_pic.py` -> `SL_TPIC = 26`) with twinkling relay star + full in-game Options menu (`SEED HEX`, `ROLL RANDOM`, `ALMANAC $ACE1`, `DISPLAY SCANLINES/FLICKER`, `SOUND ON/OFF`).
   - Added `test_m7.py` (with bit-exact Python 24LC256 I2C emulator); all **12 ROM test suites** pass at 262 scanlines, 0 bad reads/writes, stack safe.
   - Wrote full Companion Pack (`MANUAL.md`, `COMPANION-BOOK.md`, `HINT-BOOK.md`, `STRATEGY-GUIDE.md` with two traced `model/sim.py` voyages, `MAKING-OF.md`), refreshed `site/long-haul.bin`, and updated the studio `trailerwright` trailer.
   - Next: real Atari 2600 / Harmony / SaveKey playtest!
7. **After M7 (2026-12-30):** the colour pass, and then the seven things of the audit (`JOURNAL.md`, entry 15):
   - `log.inc` keeps the ledger. It looks at the credits and is told only what they were for, from the quadrant, the orbit, the port, the tow and the title. Each call is one unit of work, 25 to 43 ticks: measure before adding to it.
   - `pack.inc`, `message.inc` and `code.inc` make the report, its QR code and its page. `rom/tools/report.py` and `send.py` are the references, and `tests/test_report.py` compares every byte and square.
   - The site's documents are pages now (`pages/`, `site/style.css`), made by the studio's landing-kit.
   - To publish: `make site` in `rom/`, `node ../landing-kit/pages.mjs`, this repo, and the `reports` repo at the same time, or the codes lead nowhere.

## Working rules

- The model is the reference: build in the ROM what the model does, and test it against the model.
- Commit and push straight to `main`, and only when Michael asks.
- The AI statement lives in `AI-USE.md`, the README, the site and the manual. Nothing goes on screen in the cartridge.
- Keep the docs in step:
  - when the model's numbers change, update `model/README.md`, `README.md`, `SPEC.md` and `site/index.html`;
  - when a milestone moves, update the README, the spec and the site.
