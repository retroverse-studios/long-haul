# Journal

What was asked, what came back, what was turned down and why, in the order it happened. Newest at the bottom. Michael's words are shortened and tidied; where they are in quotation marks, only spelling and slips are changed. "The model" is the generative AI model in the session. This is the raw material for a `MAKING-OF.md` later.

The full record of earlier sessions is kept on Michael's machine in `journal-raw/retroverse-long-haul/`, which is not in git. Entries from 2026-12-02 to 2026-12-05 and 2026-12-08 to 2026-12-13 were reconstructed from the git history (`da85194` through `bd6703f`), `SPEC.md`'s dated decision sections, and `docs/handover.md`. The 2026-12-06 session comes directly from `journal-raw/retroverse-long-haul/2877050e-2a56-465e-9316-b945d9fe77bb.jsonl`, and entries from 2026-12-13 onward come directly from the working sessions.

Each entry has: **asked**, **came back**, **turned down or changed**, **decided**, **mistakes / how the build went**, **open**.

---

## 2026-12-02: the idea, prior art, and M0 test ROMs

### 1. From Collateral to a space trader (`da85194`–`74ffab5`)

**Asked.** Can an Atari 2600 cartridge give the feeling of travelling through a large universe and trading in it — plot a course, watch space go by, see a world come up, then dock? Collateral's square-by-square chart played well, but felt like a board game.

**Came back.** First draft of [`SPEC.md`](SPEC.md), two sheets of 2600-geometry mock-ups (`mocks/sheet.png`, `mocks/sheet2.png`, `mocks/jump.gif`), the vendored lab kit, and [`PRIOR-ART.md`](PRIOR-ART.md) tracing what *Long Haul* shares with *Stellar Track*, *Star Raiders*, *Starmaster*, *Phaser Patrol*, *Solaris*, *Pitfall!*, *Elite*, and *SunDog*, and what is new here: news at the speed of ships across a galaxy, a blind spot where news answers from ahead, and charting that brings the news closer.

**Turned down or changed.**

- **Dogfight cockpit (mock-up 9).** Dropped in favour of tactical cards so the game stays turn-based and matches the Python reference model.
- **Four alternate story outlines** (*The Last Beacon*, *The Missing Crew*, *The Frequency*, *The Inheritance*). Turned down in favour of *The Cartographer's Ghost* (with *The Last Beacon*'s followers as derelicts), because the mystery sits on the chart from minute one and turns the news-delay rule inside out.
- **8-bit Pitfall!-style shift register.** Replaced with a 16-bit Galois register (65,535 states) because an 8-bit register repeats at 255 steps and made `A-1` and `P-16` identical.

**Decided by Michael.** Name: *Long Haul*. Open world, turn-based days, 256 quadrants from a seed with 24 hand-written worlds in three tiers (ports, wild space, the edge), Concord vs Drift powers, ORRY the robot as the ship's mind and interface, the Dealer as the recurring character, fights as cards.

### 2. M0: three test ROMs judged by eye (`a43e79b`–`ca707d8`)

**Asked.** Prove the three hardest screens on real 2600 scanline budgets before building the full game: the jump, walking a generated galaxy, and a banded world beside text.

**Came back.**

1. **Test ROM 1 (the jump):** three tunnels stepped by SELECT (rainbow, grid, rays), then grey rings.
2. **Test ROM 2 (the galaxy):** walking all 256 quadrants from the 16-bit register, first with the tunnel and then without it (stars parting, deep space, flash, star growing in).
3. **Test ROM 3 (orbit):** a banded playfield disc beside 12 columns of text, every frame 262 lines.

**Turned down or changed.**

- Rainbow, grid, and ray tunnels. Michael chose grey rings ("still has the darkness of space feel as you travel"), then preferred no rings for ordinary jumps (keeping rings in reserve for special jumps).

**Decided by Michael.** All three M0 test ROMs judged and accepted ("feels good", "feel different enough", "looks good"). Orbit motion noted as next: drifting bands, pulsing light, or orbiting moon.

---

## 2026-12-03 to 2026-12-06: M1 Python model, M2 start, and first audit

### 3. M1 reference model and the Astronomy Book (`3321a64`–`4b7a2ac`)

**Asked.** Build the entire game in whole-number Python as the reference the 6507 cartridge will be tested against, plus a playable atlas generator for any seed and a landing page.

**Came back.** `model/` playing full games (500/500 story seeds finished at median 106 days under the initial trade rules), `tools/atlas.py` generating `docs/atlas.html`, the start of M2's galaxy chart in `rom/`, and the initial `site/` landing page.

**Decided by Michael (2026-12-03).** Three ways to find a world, none forced (price colours, job/story markers, or free roaming). Chart opens as the galaxy is explored. Screen-based zoom (Chart -> Quadrant -> Orbit) rather than continuous zoom. No printed chart of the sea because it changes with the seed.

### 4. Orbit motion, Audit 1, and the story's four joints (`35d3342`–`89f4afa`, from `journal-raw`)

**Asked.** After a status check, Michael asked about the remaining open questions: *"I don't mind the idea of having a compatible manual/webpage/poster, but also need to play standalone. Can we vary the 'orbit' depending on the world — sometimes drifting bands, other a moon, other time pulsing light, and then some static?"* Then he called for a full project audit: *"Can we do an audit over the project — are there any plot holes, suggestions for improvements, fixes, issues?"* Finally, *"Make sure all branches are merged, I want one single clean main line"*, and *"Please create some handover notes, I'm going to test a different harness."*

**Came back.**

- Orbit motion settled by world kind (drifting bands for farms, pulsing light for capitals/yards/Lantern Reach, orbiting moon for free ports/outposts, still for mines/rocks), and companion rules recorded so a poster never spoils the blind spot or waypoints (`35d3342`).
- The audit uncovered **13 confirmed bugs in the M2 ROM** (plus **3 more** found while fixing them — 16 total, fixed in `8254562`, including crashes returning from jumps, register drift, world/name/station decode bugs, wrong stored dangers, a long frame, nested far calls, reach ignoring fuel, and missing arrival stars), a log day-limit mismatch (`22763b8`), and **4 plot holes** in the main story.
- Four story joints proposed and adopted (`89f4afa`): (1) signals going *in* are drowned while signals coming *out* arrive a day early; (2) the cartographer sent the ship out instead of scuttling it because holding the seal is a vigil they want relieved of; (3) the Concord put out Lantern Reach because it relayed tomorrow's news into Concord trade; (4) the edge needs the top drive for power against the drowned signal's drag, not jump range.

**Decided by Michael (2026-12-06).**

- Orbit motion varies by world kind; companions are optional and never required.
- Fix all 16 M2 ROM bugs and lock in automated lockstep testing against `model/`.
- Adopt all four story joints.
- Keep one single clean `main` branch and maintain handover notes for cross-harness sessions.

---

## 2026-12-08 to 2026-12-12: Audit 2, M3 ports & jobs, and M4 news

### 5. Audit 2, 32K expansion, and M3 worlds & ports (`5d3c6be`–`4881dc4`)

**Asked.** Audit what the record and text tests could not see (the actual picture), settle M3 controls, allow trades to lose money, and build orbit, docking, trade, Halcyon Yard, and the jobs board.

**Came back.** Audit 2 found and fixed **6 bugs in the picture** (`4027314`), adding `test_picture.py`. The cartridge expanded to 32K (`1e7ac6d`). M3 shipped across `420fb94`–`4881dc4`: world selection, orbit, docking, market prices that move with the ship's last 8 trades, fuel, repairs, upgrades, the port's dock picture with blinking beacon, the jobs board, road-sign 2-page text wrapping for lines past 24 characters, and the browser player on the landing page (`447b5cc`).

**Turned down or changed.**

- 52-digit log password shortened to 28 characters (`5d3c6be`, later replaced by SaveKey).
- Guaranteed-profit trades changed so a bad bet on old news can lose money (`fecfba2`; model simulation shifted to 497/500 finished, median 138 days).
- Unskippable jumps changed so Fire skips deep space ("might get annoying" after a while, `a4bc2c2`).
- Chart dots changed from "charted" (which colour already showed) to "charted quadrant with a port" (`087bca0`).

### 6. AI transparency and M4 news overlays (`1e2f866`–`bd6703f`)

**Asked.** Put clear AI-use documentation in place across the repo and landing page, then build M4's news and market overlays on the chart.

**Came back.** [`AI-USE.md`](AI-USE.md) and matching notices (`1e2f866`–`5ce2e07`), and M4 (`110e162`): SELECT cycling all four overlays (Chart, Danger, News Age, Market Prices as heard in background units), verified in `test_news.py`, plus [`docs/handover.md`](docs/handover.md) (`bd6703f`).

---

## 2026-12-13 to 2026-12-20: post-M4 architecture review (Passes 1 & 2)

### 7. Reviewing headroom before M5 and Pass 1 (`be3acb3`)

**Asked.** Review the game after M4 and *Last Spur*'s completion, fix known M3/M4 rough edges, and start implementing Pass 1.

**Turned down or changed.**

- Staying inside 32K 3E. Expanded to **64K 3E** (`SLICES = 32`) so M5–M7 cards, cut scenes, bridge, audio, and save logic never cramp the fixed slice or force nested `FAR` calls.
- Keeping the 28-character joystick password. Settled on Port 2 SaveKey / AtariVox for M7 (full state save; works automatically in Stella and on real hardware).

**Came back.** Pass 1 (`be3acb3`): 64K 3E upgrade, reclaimed 8 unused multiply ZP bytes, trimmed `cart_fixed.inc`, split port text into paired slice `SL_PTEXT`, fixed `TAKEN_P = $FFFF` period-0 job bug, made the Blind Spot shimmer with static and read `SEALED` from turn 1, fixed `SH_TANK` chart fuel readout, marked unaffordable upgrades (`NO CR`) and hid maxed ones, added `SCANNING` + 1-frame empty-hold fast path on Market overlay, and finished M3 orbit animations (orbiting moon with behind-disc occlusion + pulsing city/beacon light).

**Mistakes / how the build went.**

- Moving `PoStr` alone into `SL_PTEXT` added nested `FAR` overhead that caused 266-line frames in `test_port.py`; moving the entire `PoBuild` into `SL_PTEXT` eliminated the overhead.
- Adding orbit animation variables before `jb_pd` in `orbit_zp.inc` shifted `jb_pd` onto `port_zp.inc`'s `pitem`, corrupting `test_jobs.py`; moved after `jb_d` with a compile-time `IF jb_pd + 2 > pitem` guard in `main.asm`.
- Using `$FF` as the hidden-sprite Y sentinel in `OrbitKern` wrapped at `y = 1` (`1 - $FF = 2 < 6`); fixed with `ORB_HIDE = $80`.

### 8. Pass 2: Drift routes, Lantern Reach early news, and true multi-seed (`d66a2d2`, `b17e681`)

**Asked.** Commit Pass 1 and move onto Pass 2: bring Drift routes, scanner, Cinder relighting, and Lantern Reach's early news into the model and ROM, and replace the baked `$ACE1` galaxy tables with dynamic multi-seed tables.

**Came back.**

- `model/` updated (`d66a2d2`): Low Harbour (`B-3`) as a Drift yard selling drives and scanners, Saltmarch (`D-13`) Drift reader alternate for waypoint 5, `SCANNER` orbit scan, Cinder (`A-11`) and early Lantern Reach relighting, soft-gated `waypoint_hint` readings, and Lantern Reach `-1 day` capped early news (29 model tests pass; 492/500 story games finish, median 152 days).
- ROM updated (`b17e681`): dynamic multi-seed `GAL_PORTMAP`, `GAL_NW_N`, `GAL_MKT`, and `GAL_SYL` built into RAM banks 4–5 (`BANK_GAL`, `BANK_NAMES`) on every new game, unrolled `NDELAY` (616 cycles worst case), `1 DAY AHEAD` news text, and `test_multiseed.py` verifying 4 distinct seeds (`$ACE1`, `$0001`, `$1234`, `$BEEF`).

**Mistakes / how the build went.**

- Decoding 3 worlds per unit in `GalBuild1` exceeded `OS_TIM`; changed to 1 world per unit and split `ChNewGame` stage 0.
- `cmp #MAX_DELAY+1` in `NDELAY` left the N flag set for delays < 31, falsely triggering `bmi` on the `-1 day` (`$FF`) check; fixed with explicit `cmp #$FF / beq`.

---

## 2026-12-22: Pass 3, UX rethink, and M5 (Port Hub & Cards)

### 9. Pass 3: Title/Options, live display switch, Bridge, and chart signposting (`37bd6b4`)

**Asked.** Commit Pass 2 and implement Pass 3.

**Came back.** Enabled `KIT_DISPLAY_SWITCH = 1` with live left-difficulty-switch `SCANLINES / FLICKER` toggling across all rooms (including `QuadKern` and `OrbitKern`); added Title & Options/Seed screen (`ROOM_TITLE`, `SL_TITLE`: 4-digit hex seed editor, random roll, `$ACE1` restore, `RESUME`/`NEW GAME`); added the Bridge status screen (`ROOM_BRIDGE`, `SL_BRIDGE`) reachable from Quadrant without docking; added chart signposting (`CkMarkers` pulsing dots + `JOB`/`SITE`/`BCN` cursor labels + `DISCOVERED` in `BANK_EXT`); fixed a half-line redraw bug in `ChFire`/SELECT; added `test_pass3.py` (all 9 ROM test files passing at 262 lines).

**Mistakes / how the build went.**

- `BrGet` ended with `ldy ga`, clobbering the Z flag of `A` so `SH_TANK == 0` displayed `/30` on Bridge; fixed with `cmp #0`.
- Both `CStrTab` (`chtext.inc`) and `TiStrTab` (`title.inc`) crossed 255 bytes and wrapped 8-bit offsets; fixed with `CTag` / 16-bit pointers and compile-time `> 255` guards.
- Drawing row 7 with 3 active jobs + `DrawStr` in one Bridge unit ran 265–269 lines; split into 2-phase build/draw units (`BRIDGE_TICKS = 34`).

### 10. Game flow check: travel, docking, dogfights, and bar encounters

**Asked.** Michael played the cartridge and asked honestly why the UX felt like it was lacking something: "Is the only way to travel via the map? ... We have a horizon ride [in *Last Spur*]. When we dock, should we make it look more like *Last Spur* where we enter a town and can enter different buildings? ... Do we ever have dog-fights in space? Any other confrontations in town — arm wrestle, bar fight — or are these a distraction or good because they can contribute to the story?"

**Came back.** Two separate recommendations:

- **Keep Chart + Jump for travel** (do not replace with a *Last Spur* horizon ride): Long Haul's identity is strategic 2D navigation on old news across four overlays; what was missing in space was M5's in-transit encounters, Orbit `SCAN`, and audio.
- **Reshape Port into a 4-place *Last Spur*-style Station Hub:** instead of one 16-item flat list on one dock picture, docking lands on a Concourse with four distinct 96×64 scenes (`EXCHANGE`, `SERVICES`/`YARD`, `BAR`, `LAUNCH`) and animated lights, plus `SELECT` to jump straight back to the chart.
- **Keep raiders as tactical cards first in M5** (revisit an optional short crosshair skirmish later only if playtesting misses arcade action), and **add story-linked bar confrontations as cards** (Drift standoff, Concord marshal check, spacer's dice wager, loose-lipped salvage pilot) rather than disconnected button-mashing mini-games.

**Decided by Michael.** "Let go with the recommendation." Commit and push Pass 3 (`37bd6b4`) and start M5.

### 11. M5: 4-scene Port Hub, Orbit SCAN, and Illustrated Card Room (working tree)

**Came back.**

- Four 96×64 Port Hub scenes (`tools/port_pic.py` -> `SL_PICS1`/`SL_PICS2`: Concourse with diegetic relay beacon, Exchange hall with ticker lamp, Services/Yard hangar with welding spark, Spaceport Bar with blinking neon sign) — moving `port_pic` out of `SL_ORBIT` also freed 814 bytes in Orbit.
- Orbit `SCAN` (0 days, 0 fuel): shows live port prices when equipped with a Scanner (preserving `orbit_zp` via `BANK_EXT`), or ORRY wild-space clues and site discovery.
- Illustrated 96×48 Card Room (`ROOM_CARD`, `SL_CARD`/`SL_CPICS`/`SL_CTEXT` with 3 animated card scenes): bit-exact Raiders on jump arrival (`M.raiders`, `SH_COIN`, `RAID_FIND = 160`, `PAY`/`FIGHT`, Drift rep 3 immunity, `SHIP DESTROYED`), Bar Rumours (30 CR pinning undiscovered wild sites onto the Chart), written-port story contacts (Kestrel Dealer, Ninefold witness, Meridian Scholar, Saltmarch Drift Reader), and dynamic 1/port/day bar confrontations.
- Added `test_m5.py` and updated `test_port.py`; all 10 ROM test files passed at 262 lines, 0 bad reads/writes.

**Mistakes / how the build went.**

- `OrbScanClr` clobbered `X` and `A` right before `cpx #1` in `OrbitInit`, making every world read `NO PORT`; moved to the end of `OrbitInit`.
- Returning from `ROOM_CARD` to `ROOM_QUAD` with `arrive = 1` kept `qsel` after `cbuf` overlaid `qrec_zp`; fixed by setting `arrive = 0` on return from `ROOM_CARD` and `ROOM_BRIDGE`.
- Exchange and Yard animated lights overlapped border/hull pixels; carved clear zones in `tools/port_pic.py`.

---

## 2026-12-25 to 2026-12-29: M6 (the search, beacons, and endings) and the journal

### 12. M6: Cut Scene Theater, dark beacons, and both endings (in progress, working tree)

**Asked.** "Continue" into M6, and check whether the project has been keeping a build journal matching the studio convention.

**Came back.**

- Built `ROOM_SCENE` (`SL_SCENE`, `SL_SPICS1`, `SL_SPICS2`, `SL_STEXT`) with five animated 96×48 cut scenes (`Wreck`, `Beacon`, `Edge`, `Seal`, `Open`).
- Wired wild/edge waypoints (`MARROW E-2`, `LAST LIGHT N-6`, `THRESHOLD L-3`) and dark beacon relighting (`CINDER A-11`, early & story `LANTERN REACH L-6` with exact Chebyshev radius-2 charting) into Orbit `SCAN`.
- Unsealing `M-4..N-5` on `SH_FLAGS` bit 6 (`CHART M-4 OPEN`) opens entry into the Blind Spot finale (`SEAL` vs `OPEN` choice + voyage summary stats + return to Title).
- Checked sibling repos (`../journal-raw/`, `last-spur`, `twenty-seven-fields`, studio `CLAUDE.md`) and created this `JOURNAL.md` at the repo root to match the studio pattern.

**Mistakes / how the build went.**

- `ScCountCharted` inside `ScInput` (~3,680 cycles) overran VBLANK when picking `OPEN` ending; moved to its own `TIME_LEFT 36` unit with a 16-byte nibble popcount lookup (~1,500 cycles).
- `ScChartRadius2` running all 256 quadrants inside `OrbInput` caused 294/314-line frames, and a first 5×5 rewrite checked `cmp #1` after `TIME_LEFT 36` (which clobbers `A` via `lda INTIM`); fixed by reloading `schart` after `TIME_LEFT 16` and charting 1 row of 5 quadrants per unit (~350 cycles).

**Open.** M5, M6, and `JOURNAL.md` committed and pushed (`1f4af4d`).

---

## 2026-12-29 to 2026-12-30: M7 (audio, SaveKey, illustrated Title, Companion Pack, and trailer)

### 13. M7: Finish, polish, Companion Pack, Strategy Guide, and trailerwright refresh (working tree)

**Asked.** "Please commit and push. We need to add some sound (warp hum, arrival/docking chime etc.). We need to add SaveKey features. And definitely need an illustrated title screen with options — although you can use switches on the Atari, for a modern game I prefer to also allow in-game setting of these, and galaxy seed setup. Need the companion pack MANUAL, HINT-BOOK etc., would also like a strategy guide — perhaps simulate a couple of games and use them as examples. Look at `trailerwright`, and make a trailer in the same style as the other games."

**Came back.**

- Committed and pushed M5 + M6 + `JOURNAL.md` (`1f4af4d`).
- **Wild Site Discovery Rewards & Emergency Tow:** wired one-time Orbit `SCAN` rewards (`EXT_VISITED`, `SC_WILD_SITE`) for all 11 non-spine written wild/edge worlds (`C-8` +2 Parts, `G-14` +60 CR, `N-12` +3 Ore, `B-15` +3 Grain, `O-8` +15 XP, `J-14` +2 Med, `P-15` +4 Fuel, `K-2` +1 Lux, `H-1` +1 Drift Rep, `O-3` +15 XP, `P-5` +5 Hull), plus Concord Emergency Tow (`-50 CR`, `+5 days`, back to Tollgate with 6 fuel) or `STRANDED` game over when hitting 0 fuel in a portless quadrant.
- **Pure 60 Hz TIA Audio (`SL_AUDIO = 24`):** 2-channel engine hooked at the start of Overscan (`kit_fixed.inc`). Channel 0 plays 10 one-shot cues (UI tick, trade chime, docking arpeggio, warp ignition, raider/tow alarm, beacon chord, ORRY telemetry chirps, refusal buzz, ending fanfare, SaveKey chirp); Channel 1 plays the live warp hum across `P_DEEP` / `P_FLASH` / `P_ARRIVE` and a quiet cosmic ostinato on the main Title screen, all controlled by persistent `EXT_MUTE`.
- **Port 2 SaveKey / AtariVox (`SL_SAVE = 25`):** open-drain 24LC256 I2C driver at EEPROM `$3100..$317F` (distinct from *Last Spur*'s `$3000..$309F`), packing 128 bytes (`"LH1!"`, ZP, `SHIP`, `CHARTED`, `JOBS`, `JB_UNITS`, `JB_AVAIL`, `LIT`, `DISCOVERED`, `EXT_VISITED`, rotl-xor checksum `$5A`). Added `SAVE` on Bridge and `LOAD GAME` on Title, with `newgame = $FE` rebuilding multi-seed `BANK_GAL`/`BANK_NAMES` on load.
- **Illustrated Title Screen & In-Game Options (`SL_TPIC = 26`, upgraded `SL_TITLE`):** 96×40 pixel-art `LONG HAUL` freighter/horizon banner (`tools/title_pic.py`) with twinkling relay star above a 5-row menu (`$ACE1 SCAN SFX ON`, `SET OUT` / `RESUME` / `NEW GAME`, `LOAD GAME`, `OPTIONS`), plus full-screen Options with 4-digit hex seed editor, random roll, Almanac `$ACE1`, live `SCANLINES / FLICKER`, and live `SOUND ON / OFF`.
- **Tests:** added `rom/tests/test_m7.py` (including a bit-exact Python 24LC256 I2C emulator on Port 2 pins) and verified all **12 ROM test suites** pass with every frame at 262 scanlines, 0 bad reads/writes, and stack safe. Updated `site/long-haul.bin`.
- **Companion Pack & Strategy Guide:** wrote [`MANUAL.md`](MANUAL.md), [`COMPANION-BOOK.md`](COMPANION-BOOK.md) (*The Concord Shipping Almanac*), [`HINT-BOOK.md`](HINT-BOOK.md) (*ORRY's Sealed Hint Book*), [`STRATEGY-GUIDE.md`](STRATEGY-GUIDE.md) (featuring two traced simulated voyages from `model/sim.py` on seed `$ACE1`: a 132-day Story Captain run and a 200-day Free Trader snowball), and [`MAKING-OF.md`](MAKING-OF.md).
- **Trailer (`../trailerwright`):** added explicit `"cart": "3E"` and a directed gameplay script to `../trailerwright/trailers/long-haul/game.json`, recorded fresh footage from the finished 64K ROM (Illustrated Title, Chart/Danger/News overlays, Orbit, all 4 Port Hub scenes, Bar Card, Hyperspace Jump, and a live Raider Ambush on the climax hit), and rebuilt both the 1080p MP4 and web copy in `site/trailer/`.

**Mistakes / how the build went.**

- Calling `AudioTick` *after* `Work` in Overscan pushed two Title frames to 263 lines; moving `AudioTick` *before* `Work` let every unit's `TIME_LEFT` account for audio automatically, and splitting Title's build/draw into 2-phase units cut Title's per-unit cost in half.
- Adding `AudioTick` in Overscan trimmed ~3 ticks from `OS_TIM`, exposing `MKP_CLR_TICKS = 44` (empty hold clear on Market overlay) stalling by 1 tick (`StClearMkp` needs 40 ticks -> lowered to `41`, and `MKT_TICKS` to `37`).
- Pulsing all 6 beacons every frame in `CkMarkers` alongside 3 jobs and `SFX_TICK` on a `SELECT` press pushed one worst-case stress frame in `test_pass3.py` to 275 lines; throttling News-overlay beacons to 3 per frame restored 14+ ticks of VBLANK margin.
- Calling `CaSfx` inside `CardCheckRaid` nested a `FAR` call inside `ROOM_QUAD` (`QUADZP_END = $EF`) and dipped SP to `$EE`; moving arrival SFX to `CardInit` and `SceneInit` removed every nested `FAR` call.
- Running `StClear` inside `SkUnpackChunk` chunk 0 took 56 ticks (266-line frame on SaveKey load); giving `StClear` its own frame (`A = 0`) before chunks `1..8` locked every load frame to 262 lines.
- `6502.ts` in `trailerwright` mis-detected the new 64K ROM as `EFSC` instead of `3E` until `"cart": "3E"` was added explicitly (`site/player-src/player.js` already forced `bankswitch_3E`).

**Open.** M7 committed and pushed (`1bc1a77`).

### 14. Per-row 14-zone colour kernel and full-screen colour palettes (working tree)

**Asked.** Commit and push M7, then add colour to the Title screen and all other 96×80 screens — following the studio pattern from *Many Worlds*: white for the info line, yellow for what the stick and fire can do, a gradient on the title logo, blue sky / green ground / distinct room palettes, and a rolling rainbow where it fits.

**Came back.**

- Inspected `../many-worlds/src/cart_fixed.inc` (`CLINE` + `ZoneOf`) and `../many-worlds/title/` (`text = $0E`, `idle = $1C`, multi-band rainbow logo).
- Upgraded the 96×80 scanline and flicker kernels (`kit_macros.inc` `CLINE`, `kit_fixed.inc`, `cart_fixed.inc` 80-byte page-aligned `ZoneOf`) to read per-row colours from 14 contiguous bytes (`ROWCOL = $F0F2..$F0FF`) in `RAM_PIC` Page 0 — zero zero-page bytes added, keeping `COL0..COL11` stride `81` untouched. Freed exact space in the fixed slice (`0 bytes free`) by removing unused `SetCursor`/`HMBL` cursor code, moving `PicCol` into `pics1.inc`/`pics2.inc`, and moving `ChDist` into `chart.inc`/`chtext.inc`.
- Added default `WHITE ($0E)` Line 1 + `YELLOW ($1E)` Line 2 in `Work`'s `.init` so Chart, Quadrant, and Orbit (`HiTail`) gain white/yellow text with zero extra bytes in `SL_QUAD` or `SL_CHART`.
- Added 11 palettes in `SL_TPIC` (`tpic.inc` `PalLoad`) + 3 card palettes in `SL_CPICS`:
  - **Title (`PAL_TITLE`):** rolling 4-band sunset-to-aurora gradient on `LONG HAUL` (`TiLight`), cyan divider, silver-white freighter, sky-blue to sapphire planet horizon, cyan status strip, and dynamic yellow highlight on the selected menu item (`PalTitleHi`).
  - **Port Hub (4 distinct rooms):** Concourse (blue sky, shimmering city skyline, white/orange freighter, steel pad, green ground), Exchange (gold ticker, emerald market board, copper storage crates, tan floor), Services/Yard (steel-blue arch, welding-yellow gantry, copper hull, slate deck), Spaceport Bar (rolling neon rainbow across top sign bands, indigo window, teal bottles, amber counter, mahogany floor) — all with white info + yellow action lines.
  - **Cards, Cut Scenes & Bridge:** red-alert Raider HUD, neon-amber Bar card, cyan ORRY aperture, themed Wreck/Beacon/Edge/Ending cut scenes, and 10-row colour-coded Bridge HUD.
- Rebuilt `site/long-haul.bin` and re-rendered the `trailerwright` trailer (`site/trailer/long-haul.mp4`) with full-colour gameplay.

**Mistakes / how the build went.**

- Caught `PicPut` clobbering `X` inside palette loops before assembling (`PalTitleHi` and `CaPic` switched to `t0` / `(tptr),y`).
- Added an alignment guard above `PosObject` in `kit_fixed.inc` after removing `SetCursor` shifted `PosObject`'s 4-byte loop across a page boundary.

**Open.** All 12/12 ROM test suites pass at 262 scanlines with colour verified visually on the full contact sheet. Awaiting Michael's review before committing the colour pass.

### 15. An audit, and all seven things on its list

**Asked.** "Please audit long-haul?" After the title you had to push left or right to see the map; it needed a how-to-use page with a QR code to the manual, like his other games; and the warp animation might have been lost. Then: "Lets do all that form 1 to 7".

**Came back.**

1. **Two bugs.** The lines of text broke up for the length of the jump's flash, and one frame after SET OUT came out the wrong length when the memory was not clear at power on, as it is not on a console. Fixed, with `test_random_ram.py`, which fills the memory with rubbish first.
2. **The map after the title.** It never needed a push of the stick: it took six or seven seconds with an almost empty screen, and turned up while the stick was being pushed. The wait is under three seconds now, and says `CHARTING THE GALAXY`.
3. **`HOW TO PLAY`** on the title: the rules on one page, and Down for a code that opens the manual. The manual, the almanac, the strategy guide, the hint book and the rest are pages of the site now, made from the markdown.
4. **The jump.** The star shrinks as you leave it, and the jump into the Blind Spot is the grey rings of the first test ROM.
5. **The Exchange** opens on something to buy when the hold is empty, and `CHART` spells out the danger.
6. **The page** no longer says "Coming Soon". It has pictures of the finished game, and says what RESET does.
7. **The voyage report.** A ledger in two banks of RAM, a code at every ending and on the bridge, and a page that draws the route and the ship's books.

**How it was checked.** `test_report.py` tells the cartridge and a Python ledger about the same chance events, over a thousand, and compares them after each. It compares every byte of eight messages and every square on the screen, has `zbarimg` read them, and plays one voyage by the stick. All 16 suites pass with every frame at 262 lines, in both displays.

**Mistakes on the way.** The first version of the ledger did too much in one frame; it was split in three. Moving the ledger's call into the port's code changed the processor's carry flag before a subtraction that had relied on it, and the list of jobs held was one out. The jobs test caught it.

**Found on the way.** The manual, the almanac and the strategy guide said a bigger hold costs 400 CR. The cartridge and the model have always charged 300. The books are put right.

**Published** the same day, when Michael said to commit and push: this repo, its page in `reports`, and its card on the studio's 2600 site, which moved out of "On the way".

### 16. The strategy guide in two parts, and the Drift Diplomat (2026-12-31)

**Asked.** Whether a book of eight voyages would spoil the story, and whether a walkthrough for each style of play was worth making or the strategy guide was enough. The answer was that the hint book is already the walkthrough, and that the guide had two gaps. Michael said yes to filling them.

**Came back.**

- **The guide is in two parts.** Trade, ships and raiders come first, with nothing of the story. The trail, the wild sites and the story voyage are behind a warning, on a page of their own in the PDF.
- **A third voyage, the Drift Diplomat,** with no gun and no shield. The bars are only in the cartridge, so `model/diplomat.py` has their rules, and `rom/tests/test_diplomat.py` flies the voyage by the stick. All 200 days, 263 steps, came out the same on the cartridge. `make test` flies the first 40.
- **Guns against friends, measured** over 200 galaxies: they earn the same, and the Diplomat has more of it in cash.

**Found on the way.** The guide said that full guns turn every raider into a free payday. Against strength 3 a captain wins 61 times in 100. It has a table of the odds now.
