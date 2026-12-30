# How Long Haul was made

*Long Haul* is finished through M7 on a 64K 3E Atari 2600 cartridge. It plays from start to finish on a real 6507 at 262 scanlines a frame, with pure TIA sound and Port 2 SaveKey saving.

Generative AI models wrote the spec, the Python model, the 6507 assembly, the test suite, the picture tools, and the companion books under my direction. [`AI-USE.md`](AI-USE.md) lists who did what. This page tells the order things happened in, what was turned down, and what changed after playing.

The game grew out of an earlier project, *Collateral*. *Collateral* proved an Atari 2600 cartridge could hold a chart, cards, and a long game, but stepping square by square felt like a board game. The question that started *Long Haul* on 2 December 2026 was simpler: can a 2600 cartridge give the feeling of crossing a large galaxy and trading in it — plot a course, watch the stars stream past, see a world grow in front of you, and drop into orbit?

## The central rule

A space trader on a small machine needs one rule the player learns by living in the world, and a mystery that turns that rule inside out.

Here the rule is **news at the speed of ships**. Outside the Concord's lit relay beacons, a price you hear from ten quadrants away is ten days old. A long trade run is a bet that the shortage will still hold when you drop out of warp. The mystery sits on every chart from minute one: four squares of static (`M-4..N-5`) that Concord locks seal off — and a dark beacon (`L-6`) that, once relit, sends prices **one day ahead** of tomorrow.

Every part of the design hangs off that one rule. You can ignore the story and trade across 256 quadrants for as long as you like, or follow ORRY's leads from Kestrel Station all the way to the sealed sector.

## Decisions, and what was turned down

| Question | Turned down | Chosen | Why |
| --- | --- | --- | --- |
| Galaxy generator | 8-bit *Pitfall!*-style shift register | 16-bit Galois shift register (65,535 states) | An 8-bit register repeats at 255 steps and made `A-1` and `P-16` identical |
| Jump animation | Rainbow, grid, and ray tunnels | Parting stars, deep space, flash, growing star (with Fire to skip) | Keeps the darkness of space; unskippable jumps got tiresome in play |
| Travel screen | A *Last Spur*-style 3D horizon ride | 16×16 Galaxy Chart with four overlays + animated jump | *Long Haul*'s game is strategic navigation on old news, not steering across prairie |
| Port UX | One flat 16-item list over a single dock picture | 4-place Port Hub (`CONCOURSE`, `EXCHANGE`, `SERVICES`, `BAR`) with four animated 96×64 scenes | Docking felt thin until a port felt like places you walk between |
| Space combat & town fights | Arcade cockpit dogfight / button-mashing bar minigames | Tactical illustrated 96×48 cards (raiders, Drift standoffs, marshal checks, dice wagers) | Keeps the game turn-based and bit-exact against the Python reference model |
| Saving | 52-digit, then 28-character joystick password | Port 2 SaveKey / AtariVox (`$3100..$317F`, 128 bytes) | Saves the whole voyage cleanly — seed, map, jobs, beacons, sites, and story — with zero typing |
| Cartridge size | Staying inside 32K 3E | 64K 3E (32 slices of 2K, pure 6507, 7 RAM banks) | Left room for multi-seed galaxy tables, 4-scene ports, illustrated cards, cut scenes, TIA audio, and SaveKey without cramping the fixed slice |
| Trade margins | Guaranteed profit on every heard buyer | Bad bets on stale news can lose money | Without risk, old news had no teeth |

## Three test ROMs before the game (M0)

Before writing a single rule of the game, three tiny test cartridges answered the hardest hardware questions on the 2600:

1. **The jump (`m0/jump`):** tested warp tunnels and streaming stars at 60 fps. Rainbow and grid tunnels were dropped; parting stars and a flash won.
2. **Walking a galaxy (`m0/galaxy`):** proved a 16-bit shift register could walk all 256 quadrants and draw a growing star, worlds, stations, and nebulae.
3. **Orbit (`m0/orbit`):** proved a banded playfield planet could share a 262-line screen with 24-column text — later expanded with drifting cloud bands, pulsing city lights, and an orbiting moon that hides behind the disc.

## The whole game in Python first (M1)

Next, the entire rule set was written in whole-number Python (`model/`) before touching cartridge code. Two automated captains play it: a story captain (finishing 492 of 500 seeds, median 152 days) and a free trader that ignores the story to measure what trading alone can earn.

The Python model is not a prototype thrown away afterward. It is the law. Every ROM build is tested in lockstep against `model/` inside a cycle-exact 6507 emulator (`rom/tests/`). When the cartridge and the model disagree, the cartridge is fixed.

## Audits, pitfalls, and what playing changed

Building a 64K bankswitched cartridge on a 1.19 MHz 6507 with 128 bytes of RAM taught the same lessons over and over:

- **Two early audits found 22 bugs.** Audit 1 (6 December) caught 16 bugs in the M2 ROM and 4 plot holes in the story (settled with four explicit story joints: drowned inbound signals, the Cartographer's vigil, why the Concord darkened Lantern Reach, and drive drag at Threshold). Audit 2 (8 December) caught 6 picture bugs that record/text tests could not see, leading to `test_picture.py`.
- **Every cycle counts at 262 scanlines.** Across M3–M7, every frame overrun came from doing too much in one VBLANK or Overscan spell: decoding 3 worlds per unit in multi-seed `GalBuild1`, counting charted bits in `ScInput`, charting a 5×5 beacon radius inside `OrbInput`, running `StClear` and unpacking 16 SaveKey bytes in the same frame, or pulsing all 6 beacons in `CkMarkers` alongside 3 jobs on a `SELECT` press. Each was solved the same way: split the work into smaller timed units (`TIME_LEFT`) and never nest `FAR` calls from tight zero-page rooms.
- **Playing caught what tests never could.** Automated tests proved the maths was right, but playing showed what felt flat or confusing:
  - Chart dots changed from "charted" (which colour already showed) to "charted quadrant with a port", then gained pulsing markers for active jobs, relay beacons, and rumoured sites.
  - The single flat port list became a 4-place station hub with four distinct illustrated scenes and `SELECT` to undock straight back to the Chart.
  - Orbit gained free `SCAN` (live prices with a Scanner, ORRY clues and one-time salvage at wild sites).
  - The Title screen moved from plain text to an illustrated 96×40 banner with an in-game Options screen for seed selection, live Scanlines/Flicker toggling, and Sound ON/OFF — so modern players do not have to reach for console switches unless they want to.
  - Running out of fuel in empty space stopped being a silent soft-lock and became a Concord Emergency Tow (`-50 CR`, `+5 days` back to Tollgate) or a clean `STRANDED` ending.

## What the last audit found

On 30 December Michael wrote that after the title you had to push the stick to see the map, that the game needed a page of instructions with a code to the manual, and that he thought the warp had been lost. Each led somewhere.

- **The stick had nothing to do with it.** The galaxy took six or seven seconds to deal, with an almost empty screen and not a word, so of course one pushes the stick, and then the map appears. No test had counted that wait as a fault. It is under three seconds now, and the screen says what is going on.
- **One frame was the wrong length** at the same moment, but only when memory was not clear at power on. Every test had started with it full of zeros, which a console does not. There is a test now that starts with rubbish in it.
- **The warp was half there.** The star you leave was meant to shrink behind you and did not. The grey rings from the first test ROM had been kept "for jumps that are not ordinary". There is one such jump in the game, and it has them now.
- **The report** was the last of the suggestions. The cartridge had never kept where you had been or what you had made there, so it needed a ledger first. The ledger is told very little: it looks at the credits, sees that they changed, and is told only what for.

## Verification

Every build is checked by 17 automated test suites (`make -C rom test`) running thousands of frames in the cycle-exact emulator: every frame locked to 262 NTSC scanlines, zero out-of-bounds memory reads or writes, stack depth verified clear of every room's zero-page variables, and full SaveKey 24LC256 I2C bit-banged save/load verified bit-for-bit across seeds.

*Long Haul* is part of RetroVerse Studios' Atari 2600 work at [2600.retroverse.studio](https://2600.retroverse.studio/). Mistakes may still hide in the dark sectors — if you spot one, please [open an issue](https://github.com/retroverse-studios/long-haul/issues).
