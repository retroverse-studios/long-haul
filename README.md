# Long Haul

A space trader for the Atari 2600, in progress: M0 and M1 are done and M2, the galaxy in the cartridge, is under way (`SPEC.md`, "Milestones"). The question it started from: can an Atari 2600 cartridge give the feeling of travelling through a large universe and trading in it? Plot a course, watch space go by, see a world come up, then dock. Collateral is on hold. It plays well, but its square-by-square chart feels like a board game.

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
- **Size.** 128K as Collateral, or 256K, we thought at first. It is 32K (`SPEC.md`, "The machine"): a seeded galaxy needs little room. Pictures of worlds, words and cards take the space.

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

Notes for whoever picks Long Haul up next, person or agent. Brought up to date on 2026-12-08.

### Where it stands

- **M0, the three test ROMs** (`m0/`): done, judged by Michael.
- **M1, the model** (`model/`): done. Python plays whole games; the story captain finishes 497 seeds of 500, median 138 days (since trades can lose, 2026-12-08; 500 of 500, median 106, before).
- **M2, the galaxy in the cartridge** (`rom/`): built and tested against the model, waiting on Michael's eye. A 32K 3E cartridge on the lab kit with two rooms:
  - the chart: 16 by 16 quadrants, the cursor, SELECT steps the overlays (charted and in reach; danger; news and market from M4), fire jumps;
  - the quadrant: the jump in, the star growing, the quadrant's worlds, station and nebula, two lines of text.
- **M3, worlds and ports** (`rom/`): under way. Two more rooms, and the ship's state in RAM bank 3:
  - on the quadrant screen the stick steps through the worlds and CHART, and fire acts;
  - orbit: the world large in its kind's colour, farms' and capitals' bands drifting, DOCK and LEAVE; docking costs a day unless the ship is docked there already;
  - the port: the stick steps through the goods traded there, fuel, repairs, a yard's upgrades and LEAVE; fire asks how many, from the most, the stick up and down changes it, fire does it, left backs out. Prices move with the ship's own trades, as in the model.
  - the port's picture: a dock with the freighter on its pad and a beacon that blinks (`rom/tools/port_pic.py`, one picture for every port for now);
  - the drive and the scanner at Halcyon Yard (F-6), and the chart's range following the drive;
  - the chart's dot marks a charted quadrant with a port;
  - the jobs board, as the model's: a job three days in four, cargo or a passenger to a world within six quadrants, paid on docking there by its day. JOB in the port's list shows it, fire shows it in full and takes it, and the jobs held follow it in the list. Docking works the board out (about three quarters of a second, in the orbit), delivers, and writes the job lines into RAM bank 3; the port only reads them.
  - lines longer than 24 letters show in two pages, as a roadside sign does: the first 24 letters, then the rest, swapping about every two seconds (128 frames). A word or name is never cut: one that would cross column 24 starts the second page. This covers the quadrant's names (the longest, O-8's, is 36 letters), the world chosen, the orbit's line and the job lines.
  Still to do in M3: the moon and the pulsing light in orbit.
- **M4, news** (`rom/`): built and tested against the model, waiting on Michael's eye. SELECT now steps four overlays on the chart:
  - chart (charted and in reach) and danger, as before;
  - news: white where the news is two days old or less, grey where it is older. The age is the model's: the distance to the ship, or by way of the lit beacons if that is quicker, capped at 30 days. The line under the cursor says how old (TODAY, 1 DAY OLD, 6 DAYS OLD);
  - market: yellow where a world pays well, as the news has it, for something in the hold (more than a quarter above the usual price; about the best fifth of buyers), brown elsewhere. The line under the cursor gives the best good and price heard there, NO BUYER or HOLD EMPTY. The cartridge hears the prices in the background, one at a time, so the overlay lights up two or three seconds after it is chosen.
  Lighting the dark beacons and Lantern Reach's early news wait for M6, raiders as heard for M5.
- **M5 to M7:** not started (`SPEC.md`, "Milestones").

Two audits so far. The first (2026-12-06) found 13 bugs in the M2 ROM; the second (2026-12-08) found six in its picture, which the tests of the record and the text could not see. All are fixed, and `rom/tests/test_picture.py` now checks the picture's variables and the chart's dots. The ship's log became 28 characters on 2026-12-08 (`SPEC.md`, "The ship's log").

### Running it

| What | Command | From |
| --- | --- | --- |
| Model tests (23) | `python3 -m pytest model` | the root |
| 500 story games, 100 trader games | `python3 -m model.sim` | the root |
| One game, step by step | `python3 -m model.sim --trace 42` | the root |
| Build the cartridge | `make` (or `make -B`) | `rom/` |
| ROM against the model (six files) | `make test` | `rom/` |
| Frame timing and screenshots | `make check` | `rom/` |
| Play it | `stella build/longhaul.bin` | `rom/` |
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
- **The drive is exFAT,** so macOS litters `._*` files everywhere. Git ignores them; ignore them in listings too.

### Things that look wrong and are not

- **Screenshots of the chart show half its text.** The kit's 24-column text shows alternate pairs of letters on alternate frames. Two frames together read whole.
- **The ROM tests poke the ship's position** into zero page to reach far quadrants. The ROM still walks its register there and decodes the quadrant itself.
- **`docs/atlas.html` and `site/atlas.html`** are both the atlas; `site/` is what GitHub Pages publishes.
- **The station is violet beside a nebula.** The ball and the playfield share a colour register.

### Known and not yet fixed

- **The 260-line frame at start-up.** The checker sees it at frame 51; the kit's own emulator sees 262 on every frame, so `make test` cannot. The cause is not found.
- **The stack has no room to spare in the port.** Its variables end at `$F3`, so PortWork has 10 bytes of stack and a FarCall takes 5. That is why the jobs board is worked out in the orbit, which has 13 bytes of zero page free, and the port only reads RAM bank 3. The tests check each room's stack against its own variables (`rom/tests/rig.py`).
- **The port and the words are full:** the port has 1 byte of zero page and 8 bytes of its slice left, the words' slice (5) 14 and the fixed slice 1. Its picture, its world, its start and its trade record sit in the jobs slice (9); the market worlds and their names in slice 10. Slices 11 to 14 are free.
- **Text has no time to spare.** Half a quadrant line with a word moved to page two takes up to 2,870 cycles of the 2,944 it is given; a quarter of a job line up to 3,410 of 3,456 (at the largest day numbers). The tests check both.
- **Holding the stick does not repeat** in the port's amount. The amount starts at the most, so it is rarely far from what is wanted.
- **The kit's 3E test on real cartridges is not yet run.** The game has been played from a Harmony cartridge on a real Atari 2600. `kit/tests/3e/HARDWARE.md` has the test for the UnoCart, PlusCart and Harmony, with its table still empty.
- **In the model:** a job delivered can be taken again from its board after the log is read back in the same six days (the board's memory is not in the log). Small, and left.

### Next

1. **Michael judges M2 in Stella.** Move the cursor, step the overlays, jump near and far, look at a written world (Tollgate is home, H-9). Anything he wants changed is M2 work.
2. **The rest of M3:** the moon (it needs a test, since the text holds both players and their missiles) and the pulsing light in orbit. Michael to judge the port's picture and the jobs board.
3. **Before M5:** each Concord gate on the story (the scholar at Meridian, the drive at Halcyon Yard) needs a Drift route, or a player who sides with the Drift can be locked out of the search once cards move reputation.
4. **Michael judges M4 in Stella:** the news and market overlays (SELECT), with goods in the hold.
5. **M6:** relit Lantern Reach brings news a day ahead to the quadrants round it, capped to its reach and one day. It is in the spec, not yet in the model.
