# Long Haul

A space trader for the Atari 2600: M0 through M7 are built and verified on a 64K 3E cartridge (`SPEC.md`, "Milestones"), with 17 automated ROM test suites locked to 262 scanlines. The question it started from: can an Atari 2600 cartridge give the feeling of travelling through a large universe and trading in it? Plot a course, watch space go by, see a world come up, then dock. Collateral is on hold. It plays well, but its square-by-square chart feels like a board game.

**Play it, and the documents as pages:** https://long-haul.retroverse.studio/

**Companion Pack:** [`MANUAL.md`](MANUAL.md) · [`COMPANION-BOOK.md`](COMPANION-BOOK.md) (*The Concord Shipping Almanac*) · [`HINT-BOOK.md`](HINT-BOOK.md) (*ORRY's Sealed Hint Book*) · [`STRATEGY-GUIDE.md`](STRATEGY-GUIDE.md) (*Captain's Strategy Guide & Worked Voyages*) · [`MAKING-OF.md`](MAKING-OF.md) · [`JOURNAL.md`](JOURNAL.md) · [`AI-USE.md`](AI-USE.md)

`SPEC.md` is the first draft of the game. `m0/jump/` is the first test ROM: the jump, running on the 2600 (see its README). `rom/` is the cartridge itself (M2). `model/` is M1, the whole game in Python and the reference the cartridge is checked against: `python3 -m model.sim` plays and measures five hundred games, and `python3 -m pytest model` runs the tests. `python3 tools/mock.py mocks/` and `tools/mock2.py` draw the mock-ups (`mocks/sheet.png`, `mocks/sheet2.png`), and `tools/jump_gif.py` the jump (`mocks/jump.gif`). They are drawn at 2600 geometry in the lab kit's font. They are not kernel output.

## How it is made

The game is Michael Borck's: the idea, its direction and every decision. The spec, the model, the assembly, the tests, the tools and most of the writing are developed with the help of generative AI models, working under his direction. He reviews, edits and approves all of it. Every build is checked against the Python model in a cycle-exact emulator, frame by frame. `AI-USE.md` says who does what and how the work is checked.

## What came before

`PRIOR-ART.md` names the games Long Haul takes ideas from, on the 2600 and beyond, what is different here, and what we claim is new: news at the speed of ships across a galaxy, the blind spot where news comes from ahead, and charting that brings the news closer. The chart, the warp and docking are shared with Stellar Track, Star Raiders, Starmaster, Phaser Patrol and Solaris.

## Mock-ups

1. **The star map.** 30 worlds coloured by kind, the jump range as a ring, the course in gold, jump by jump. Two lines under it: where, how far, how old the news is.
2. **In transit.** Stars stream out from the middle and the next world grows. A day counter. A card can stop you.
3. **In orbit.** The world fills half the screen, banded a colour a line. Prices as heard, and how old that news is. DOCK, SCAN, JUMP.
4. **The bridge.** Amber, four panes: status, sector, jobs, ship. SELECT steps the pane.
5. **Plot by keypad.** With the 12-key controller, key in a world's number and press # to go. The joystick does the same on the map.

## Can the 2600 do it?

- **The map.** The lab kit's 96 by 80 picture in cartridge RAM can hold any dots, so worlds can sit anywhere. A cursor and labels as Collateral's chart has them.
- **Transit.** A starfield of moving dots is a classic: missiles and the ball, re-placed down the screen. A world growing is a 48-dot sprite, a colour a line.
- **Orbit.** Text in a column beside a large disc needs a kernel of its own: the disc as playfield or a 48-dot sprite, the text as the kit draws it. To be tested.
- **The bridge.** Four panes of 12 characters fit the kit's 24-column text, two across. Amber is one colour.
- **The keypad.** Stella and the Harmony support the 12-key controller. The joystick must do everything as well.
- **Size.** 64K 3E (32 slices of 2K, pure 6507; expanded from 32K after M4 per `SPEC.md`, "Settled (2026-12-13)"): a seeded galaxy needs little room, while M5–M7 cards, cut scenes, bridge, audio and log need the headroom.

## Decisions

The early open questions (turns, how many worlds, fighting, setting, keypad) are settled in `SPEC.md`, "Settled", with what is still open.

## Sources

- [BSD trek(6)](https://man.netbsd.org/NetBSD-10.1/trek.6), [Debian bsdgames](https://sources.debian.org/src/bsdgames/2.17-35/trek/move.c)
- [Star Trader (Wikipedia)](https://en.wikipedia.org/wiki/Star_Trader), [Trade Wars (Break Into Chat)](https://breakintochat.com/wiki/Trade_Wars)
- [Space Trader download and source (spronck.net)](https://www.spronck.net/spacetrader/STDownload.html), [Space Trader (Wikipedia)](https://en.wikipedia.org/wiki/Space_Trader_(Palm_OS))
- [TWClone](https://twclone.sourceforge.net), [rdearman/twclone](https://www.github.com/rdearman/twclone)
- [Elite's galaxy and system seeds](https://elite.bbcelite.com/deep_dives/galaxy_and_system_seeds.html), [twisting the seeds](https://elite.bbcelite.com/deep_dives/twisting_the_system_seeds.html)
- [Starmaster](https://en.wikipedia.org/wiki/Starmaster), [Star Raiders](https://en.wikipedia.org/wiki/Star_Raiders), [Solaris](https://en.wikipedia.org/wiki/Solaris_(video_game))
- [SunDog: Frozen Legacy](https://Www.wikipedia.org/wiki/SunDog:_Frozen_Legacy), [laanwj/sundog](https://github.com/laanwj/sundog)

## The second sheet (`python3 tools/mock2.py mocks/`)

6. **The jump.** Key in a quadrant code (F-11), a tunnel of rings closing in, then a flash and the new quadrant. The one animation worth having.
7. **A quadrant from one byte.** Pitfall!'s trick. Its 255 screens come from an 8-bit shift register: one step per screen right, one step back per screen left, nothing stored. Here each quadrant's byte gives the star (2 bits), how many worlds (2), a station (1), a nebula (1) and how dangerous it is (2). One catch, shown by the tool: 255 states for 256 quadrants means A-1 and P-16 come out the same. A 16-bit register, or mixing in the quadrant's x and y, fixes it.
8. **The bar.** A still picture with a blinking sign, and the quest as a card, as Collateral's cards are. Port, store and bar can each be one picture like this.
9. **A dogfight.** Two raiders, a crosshair, the cockpit as playfield. Short and optional: fight, or pull back and run. The 2600 does this well. It is also the part most like Starmaster.
10. **The ship's log.** Collateral's password, longer: the galaxy's seed, where you are, the ship, the cargo, the credits, and the quests done as bits.

### A shape for it

- **Two layers of universe.** 256 quadrants made by the register: stars, worlds, stations, danger, all generated. Over them, a few dozen worlds written by hand and placed at fixed codes, where the quests and stories are. The generated ones are the sea; the written ones are the islands.
- **Quests as cards.** Collateral's deck compiler already proves every card can show and every story can end. Quest givers sit in bars.
- **The log keeps quests as flags.** The galaxy is remade from the seed, so only the ship and the flags need saving. It came to 28 characters (`SPEC.md`, "The ship's log").
- **Animation budget.** Keep the jump, the arrival and docking. Make port, store and bar still pictures, with one thing that moves (a sign, a light). Drop walking about inside the ship.

## Working on it

Notes for whoever picks Long Haul up next, person or agent. Brought up to date on 2026-12-13.

### Where it stands

- **M0, the three test ROMs** (`m0/`): done, judged by Michael.
- **M1, the model** (`model/`): done. Python plays whole games; the story captain finishes 492 seeds of 500, median 152 days (since Pass 2 added Drift routes, scanner, Cinder relighting, and Lantern Reach `-1 day` early news; 497 of 500, median 138, before).
- **M2, the galaxy in the cartridge** (`rom/`): built and tested against the model, waiting on Michael's eye. A 64K 3E cartridge on the lab kit with eight rooms (Title/Options, Chart, Quadrant, Bridge, Orbit, 4-place Port Hub, Illustrated Card Room, and Cut Scene Theater) and true multi-seed galaxies built dynamically into RAM banks 4–5:
  - Title and Options/Seed screen: choose any 16-bit seed (defaulting to Almanac survey seed `$ACE1`, or roll random), `SET OUT` / `RESUME` / `NEW GAME`, and live `SCANLINES / FLICKER` display toggle synced with the left difficulty switch;
  - the chart: 16 by 16 quadrants, the cursor, SELECT steps the overlays (charted and in reach; danger; news and market from M4), fire jumps, pulsing markers and cursor labels for active job destinations, relay beacons, and discovered sites;
  - the quadrant: the jump in, the star growing, the quadrant's worlds, station and nebula, two lines of text, and `> BRIDGE` (reachable without docking) showing ship status, upgrades, rep, cargo, active jobs, and ORRY's current lead.
- **M3, worlds and ports** (`rom/`): built and tested against the model. Two more rooms, and the ship's state in RAM bank 3:
  - on the quadrant screen the stick steps through the worlds and CHART, and fire acts;
  - orbit: the world large in its kind's colour, each moving by kind and written world (drifting bands for farms, pulsing city/beacon light for capitals, yards and Lantern Reach, orbiting moon with behind-disc occlusion for free ports and outposts, still for mines and barren rocks), DOCK and LEAVE; docking costs a day unless the ship is docked there already;
  - the port: the stick steps through the goods traded there, fuel, repairs, a yard's upgrades (hiding maxed upgrades and marking unaffordable ones) and LEAVE; fire asks how many, from the most, the stick up and down changes it, fire does it, left backs out. Prices move with the ship's own trades, as in the model.
  - the port's picture: a dock with the freighter on its pad and a beacon that blinks (`rom/tools/port_pic.py`, one picture for every port for now);
  - the drive and the scanner at Halcyon Yard (F-6), and the chart's range following the drive;
  - the chart's dot marks a charted quadrant with a port, and the Blind Spot (`M-4..N-5`) shimmers with static from turn 1 and reads `SEALED`;
  - the jobs board, as the model's: a job three days in four, cargo or a passenger to a world within six quadrants, paid on docking there by its day. JOB in the port's list shows it, fire shows it in full and takes it, and the jobs held follow it in the list. Docking works the board out (about three quarters of a second, in the orbit), delivers, and writes the job lines into RAM bank 3; the port only reads them.
  - lines longer than 24 letters show in two pages, as a roadside sign does: the first 24 letters, then the rest, swapping about every two seconds (128 frames). A word or name is never cut: one that would cross column 24 starts the second page. This covers the quadrant's names (the longest, O-8's, is 36 letters), the world chosen, the orbit's line and the job lines.
- **M4, news** (`rom/`): built and tested against the model, waiting on Michael's eye. SELECT now steps four overlays on the chart:
  - chart (charted and in reach) and danger, as before;
  - news: white where the news is two days old or less, grey where it is older. The age is the model's: the distance to the ship, or by way of the lit beacons if that is quicker, capped at 30 days. The line under the cursor says how old (TODAY, 1 DAY OLD, 6 DAYS OLD);
  - market: yellow where a world pays well, as the news has it, for something in the hold (more than a quarter above the usual price; about the best fifth of buyers), brown elsewhere. The line under the cursor gives the best good and price heard there, NO BUYER or HOLD EMPTY. The cartridge hears the prices in the background, one at a time, so the overlay lights up two or three seconds after it is chosen.
  Lighting the dark beacons and Lantern Reach's early news wait for M6, raiders as heard for M5.
- **M5, people & cards** (`rom/`): built and tested against the model (`test_m5.py`):
  - **4-place Port Hub:** docking lands on the Concourse (`EXCHANGE`, `SERVICES`/`YARD`, `BAR`, `LAUNCH`), each with its own 96×64 still scene and animated detail (diegetic relay beacon, price ticker lamp, welding spark, blinking neon bar sign), plus `SELECT` to undock straight to the Chart;
  - **Orbit `SCAN`:** free orbital scan reveals live market prices when equipped with a Scanner, or ORRY wild-space clues (and logs discovered sites);
  - **Illustrated 96×48 Card Room:** raiders on jump arrival matching `model/game.py` bit-for-bit (`PAY` or `FIGHT`, Drift rep 3 immunity), Bar Rumours (30 CR to pin undiscovered wild sites onto the Chart), written-port story contacts (Kestrel Dealer, Ninefold witness, Meridian Scholar, Saltmarch Drift Reader), and dynamic bar confrontations (Drift standoff, Concord marshal check, spacer's dice wager, salvage pilot).
- **M6, the search** (`rom/`): built and tested against the model (`test_m6.py`):
  - **Dark beacon relighting:** `CINDER` (`A-11`) and `LANTERN REACH` (`L-6`, early or on the spine) relight for 2 parts, charting every non-blind quadrant within radius 2 and activating Lantern Reach's `1 DAY AHEAD` early news;
  - **All 8 waypoints & Cut Scene Theater:** five animated 96×48 cut scenes (`Wreck`, `Beacon`, `Edge`, `Seal`, `Open`) for `MARROW`, `LANTERN REACH`, `CINDER`, `LAST LIGHT`, `THRESHOLD`, and both Blind Spot endings (`SEAL` or `OPEN`) with final voyage stats;
  - **Blind Spot unsealing:** completing `THRESHOLD` (`L-3`) unseals `M-4..N-5` on the Chart (`CHART M-4 OPEN`) so the ship can enter the finale.
- **M7, finish** (`rom/`): built and tested (`test_m7.py`; all 12 ROM test suites passed at 262 scanlines when it was done):
  - **Illustrated Title Screen & In-Game Options (`SL_TPIC`, `SL_TITLE`):** 96×40 pixel-art `LONG HAUL` freighter/horizon banner with twinkling relay beacon, live status strip (`$ACE1 SCAN SFX ON`), `SET OUT` / `RESUME` / `NEW GAME` / `LOAD GAME` / `OPTIONS`, 4-digit hex seed editor, random seed roll, Almanac `$ACE1` restore, live `SCANLINES / FLICKER` toggle, and live `SOUND ON / OFF` toggle;
  - **Pure 60 Hz TIA Audio (`SL_AUDIO`):** 2-channel sound engine with warp hum (deep-space drone, flash burst, decelerating arrival wind-down), quiet Title cosmic ostinato, docking chime, trade/upgrade/job blips, menu ticks, raider klaxon, beacon ignition chord, ORRY telemetry chirps, ending fanfare, and SaveKey data chime — all silenced cleanly by `SOUND OFF`;
  - **Port 2 SaveKey / AtariVox (`SL_SAVE`):** full 128-byte voyage save/load over open-drain 24LC256 I2C at EEPROM `$3100..$317F` (`SAVE` on Bridge, `LOAD GAME` on Title, rebuilding multi-seed `BANK_GAL`/`BANK_NAMES` on load);
  - **Wild Site Discovery Rewards & Emergency Tow:** all 11 non-spine written wild/edge worlds grant one-time illustrated Orbit `SCAN` rewards (`EXT_VISITED`), and hitting 0 fuel in a portless quadrant triggers Concord Emergency Tow (`-50 CR`, `+5 days`, back to Tollgate with 6 fuel) or a clean `STRANDED` ending;
  - **Companion Pack & Trailer:** `MANUAL.md`, `COMPANION-BOOK.md`, `HINT-BOOK.md`, `STRATEGY-GUIDE.md` (with voyages flown by `model/sim.py` and `model/diplomat.py`), `MAKING-OF.md`, and refreshed `site/trailer/long-haul.mp4`.

- **After M7** (`rom/`, 2026-12-30): colour a row at a time on every screen; `CHARTING THE GALAXY` and a quicker start; `HOW TO PLAY` with a code for the manual (`SL_HOW`); the star that shrinks on leaving, and rings into the Blind Spot (`SL_JUMP`); the ledger and the voyage report (`SL_LOG`, `SL_CODE`, `SL_MESS`), whose page is in the `reports` repo.

Three audits so far. The first (2026-12-06) found 13 bugs in the M2 ROM; the second (2026-12-08) found six in its picture, which the tests of the record and the text could not see. The third (2026-12-30) found two: text that broke up in the jump's flash, and one odd frame that only shows when memory is not clear at power on, so `test_random_ram.py` now starts with rubbish in it. All are fixed, and `rom/tests/test_picture.py` now checks the picture's variables and the chart's dots. The ship's log became 28 characters on 2026-12-08 (`SPEC.md`, "The ship's log").

### Running it

| What | Command | From |
| --- | --- | --- |
| Model tests (29) | `python3 -m pytest model` | the root |
| 500 story games, 100 trader games | `python3 -m model.sim` | the root |
| One game, step by step | `python3 -m model.sim --trace 42` | the root |
| Build the cartridge | `make` (or `make -B`) | `rom/` |
| ROM against the model (seventeen files) | `make test` | `rom/` |
| Frame timing and screenshots | `make check` | `rom/` |
| The report's edition | `python3 tools/report.py check` | `rom/` |
| The site's documents, from the markdown | `node ../landing-kit/pages.mjs`, then `... check` | the root |
| Play it | `stella -type 3E -rc savekey build/longhaul.bin` | `rom/` |
| The atlas of a seed (`docs/atlas.html`) | `python3 tools/atlas.py --seed N --out FILE` | the root |

In Stella the arrows move, space is fire, F1 is SELECT and F2 is RESET.

Tools: `dasm` and `stella` from Homebrew, `node`, `python3`. Expect `make test` ALL PASS, and `make check` TIMING OK with one odd frame (frame 51 is 260 lines, at start-up).

`make check` runs `node ~/.claude/skills/atari-2600/scripts/check.mjs`, which is outside the repo; if it moves, set `CHECK` in `rom/Makefile`. Its emulator is 6502.ts, not Stella. `make test` needs nothing outside the repo: `rom/tests/` drives the cartridge in the kit's own 6507 (`kit/tools/labtest.py`) beside `model/`.

### Rules the work keeps

- **The model is the reference.** When the ROM and `model/` disagree, one has a bug, and the model wins unless it is shown wrong. New rules go into the model first, then the ROM, then a test that compares them.
- **Every frame is 262 lines.** Work runs in units that finish, each started only if the timer has room (`kit/KIT.md`, "Work in units"). Each unit's budget sits beside its measured worst case in the source (`*_TICKS`).
- **The ROM draws coins in the model's order** (`model/README.md`, "The order of a turn").
- **Michael decides.** Design choices are his; the spec marks them settled with a date and his words where he gave them. Recommend, then ask. Commit and push only when he asks.
- **The writing is plain:** short sentences, no sales words, no inflated claims. Commits end with a co-author line for the assistant.
- **The AI statement** lives in `AI-USE.md`, the README, the site and the manual. Nothing goes on screen in the cartridge.
- **Keep the docs in step:** when model numbers change, update `model/README.md`, `README.md`, `SPEC.md` and `site/index.html`; when a milestone moves, update `README.md`, `SPEC.md` and `site/index.html`.
- **The drive is exFAT,** so macOS litters `._*` files everywhere. Git ignores them; ignore them in listings too.

### Things that look wrong and are not

- **Screenshots of the chart show half its text.** The kit's 24-column text shows alternate pairs of letters on alternate frames. Two frames together read whole.
- **The ROM tests poke the ship's position** into zero page to reach far quadrants. The ROM still walks its register there and decodes the quadrant itself.
- **`docs/atlas.html` and `site/atlas.html`** are both the atlas; `site/` is what GitHub Pages publishes.
- **The station is violet beside a nebula.** The ball and the playfield share a colour register.

### Known and not yet fixed

- **The 260-line frame at start-up.** The checker sees it at frame 51; the kit's own emulator sees 262 on every frame, so `make test` cannot. The cause is not found.
- **Zero-page & slice headroom (64K 3E):** After Pass 2, the 8 unused multiply ZP bytes (`pSL..pDH`) are reclaimed when `KIT_NO_MULTIPLY = 1` (leaving 12/9/16/9 bytes free in Chart/Quad/Orbit/Port), the fixed slice has **105 bytes** free, Port (Slice 8) has **607 bytes** free (`SL_PTEXT` Slice 12 has 1155 B), `SL_JOBW` (Slice 10) has **1539 bytes** free, `SL_CHTEXT` (Slice 11) has **460 bytes** free, `SL_RULES` (Slice 4) is full (0 B free). That was after Pass 2: `docs/handover.md` has the table as it is now.
- **Multi-seed RAM banks 4–5:** `BANK_GAL` (RAM bank 4: `GAL_PORTMAP`, `GAL_NW_N`, `GAL_MKT`) and `BANK_NAMES` (RAM bank 5: `GAL_SYL`) are built dynamically on new game for any 16-bit seed (defaulting to `$ACE1`), replacing the baked `$ACE1` tables.
- **Chart gotchas:** `mk_*` shares zero page with `buf` (market work runs only while scan and text are idle), and `ChQuad` overwrites `X`.
- **Text has no time to spare.** Half a quadrant line with a word moved to page two takes up to 2,870 cycles of the 2,944 it is given; a quarter of a job line up to 3,410 of 3,456 (at the largest day numbers). The tests check both.
- **Holding the stick does not repeat** in the port's amount. The amount starts at the most, so it is rarely far from what is wanted.
- **The kit's 3E test on real cartridges is not yet run.** The game has been played from a Harmony cartridge on a real Atari 2600. `kit/tests/3e/HARDWARE.md` has the test for the UnoCart, PlusCart and Harmony, with its table still empty.
- **In the model:** a job delivered can be taken again from its board after the log is read back in the same six days (the board's memory is not in the log). Small, and left.

### Next

1. **Discoverability & core UX (Pass 3 — `SPEC.md`, "Settled (2026-12-13)"):**
   - Title + Options/Seed (defaulting to canonical Almanac seed `$ACE1`, or roll/enter any 16-bit seed) + live `SCANLINES / FLICKER` toggle (`KIT_DISPLAY_SWITCH`); the Bridge/Status room; chart markers for active jobs, beacons, and discovered sites.
2. **M5, people:** bars (including rumours that pin wild-space sites onto the chart), side quests, ORRY and the dealer, raiders as cards (and raiders as heard on the chart), rank and reputation.
3. **M6, the search:** illustrated 96 by 48 cut scenes for the 8 waypoints and both endings, relighting dark beacons, Lantern Reach's early news, and the Blind Spot.
4. **M7, finish:** Port 2 SaveKey / AtariVox full-state save (password dropped for now), dedicated TIA audio slice (`SL_AUDIO`), `MANUAL.md`, `COMPANION-BOOK.md` (written for canonical seed `$ACE1`), `HINT-BOOK.md`, and real hardware verification.
