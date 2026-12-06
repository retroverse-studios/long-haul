# Long Haul

A space trader for the Atari 2600, in progress: M0 and M1 are done and M2, the galaxy in the cartridge, is under way (`SPEC.md`, "Milestones"). The question it started from: can an Atari 2600 cartridge give the feeling of travelling through a large universe and trading in it? Plot a course, watch space go by, see a world come up, then dock. Collateral is on hold. It plays well, but its square-by-square chart feels like a board game.

`SPEC.md` is the first draft of the game. `m0/jump/` is the first test ROM: the jump, running on the 2600 (see its README). `rom/` is the cartridge itself (M2). `model/` is M1, the whole game in Python and the reference the cartridge is checked against: `python3 -m model.sim` plays and measures five hundred games, and `python3 -m pytest model` runs the tests. `python3 tools/mock.py mocks/` and `tools/mock2.py` draw the mock-ups (`mocks/sheet.png`, `mocks/sheet2.png`), and `tools/jump_gif.py` the jump (`mocks/jump.gif`). They are drawn at 2600 geometry in the lab kit's font. They are not kernel output.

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
- **Size.** 128K as Collateral, or 256K. A seeded galaxy needs little room. Pictures of worlds, words and cards take the space.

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
- **The log keeps quests as flags.** The galaxy is remade from the seed, so only the ship and the flags need saving. 20 letters hold about 100 bits.
- **Animation budget.** Keep the jump, the arrival and docking. Make port, store and bar still pictures, with one thing that moves (a sign, a light). Drop walking about inside the ship.
