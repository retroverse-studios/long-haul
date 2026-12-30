# Long Haul: spec, first draft

Written 2026-12-02, after the mock-ups (`mocks/sheet.png`, `mocks/sheet2.png`, `mocks/jump.gif`), and revised the same day with Michael's first answers: a search with side quests, rank and reputation, an open world, a new galaxy, a crew with a robot, the keypad as an option; then fights as cards, the log as a long run of digits, and the name, Long Haul. Figures are targets until a model or a build measures them. Where Michael has not decided, this draft says what it recommends and marks it **Open**. The questions are gathered at the end.

## The game in a paragraph

A space trader for the Atari 2600 with a galaxy too big to see at once. You fly a small freighter across 256 quadrants of a galaxy made from a seed. You plot a course, watch the stars stream past, arrive, take the ship into orbit and dock. You trade, take work from people in bars, and follow stories from world to world. News travels at the speed of ships: everything you know about a far quadrant is as old as the trip that brought it. Some of the galaxy is written by hand, a few dozen worlds with people and quests. The rest is made from a seed, so the cartridge holds the rules rather than the map. A Port 2 SaveKey or AtariVox (and Stella's virtual SaveKey) keeps your game.

## What makes it this game

The galactic chart, the warp between quadrants and docking are not new on the 2600. Stellar Track (1981) has a galaxy map that fills in as you scan; Star Raiders and Starmaster (1982) have the chart, the warp and starbases; Phaser Patrol (1982) starts with most of its map unknown; Solaris (1986) has quadrants that turn hostile. `PRIOR-ART.md` names them all, with what Long Haul takes from each. What sets this game apart, in order of weight:

1. **News at the speed of ships, across a galaxy.** Collateral's rule at a bigger scale. Prices, pirates, shortages and quests are known as they were when word left them. A long course is a bet on old news. We found no game that builds trading round it.
2. **The blind spot.** In a galaxy where all news is old, one sector answers with news from ahead. The game's own rule becomes its mystery.
3. **Charting that brings the news closer.** Stellar Track and Phaser Patrol fill in the map as you go. Here, lighting a relay beacon also makes the news from round it fresher, so exploring changes what you know, not only what you can see.

And two that are not new, but are rare on this console: a galaxy from a seed with hand-written worlds in it (Pitfall!'s trick and Elite's), and a journey where things happen in transit (hails, distress calls, drive faults, raiders, as cards).

## Screens

Every screen is the lab kit's: a 96 by 80 picture or text in 24 columns, plus what Collateral added. The player is never more than one button from the bridge.

| Screen | What | Mock-up |
| --- | --- | --- |
| Title & options | Set out, seed, display mode (scanlines/flicker), resume, load log or SaveKey | Last Spur Rooms 0–1 |
| The bridge | Ship status: credits, fuel, hull, hold, upgrades, rank, reputation, active jobs, ORRY's lead | 4 |
| The galaxy chart | 16 by 16 quadrants, coloured by an overlay (in reach, danger, market, news age), port/beacon/destination markers, visible blind spot, cursor, course | 1 |
| The jump | Code keyed in, the stars stream out, the tunnel, the flash | 6, `jump.gif` |
| The quadrant | Its star, its worlds, a station, a nebula, danger marks | 7 |
| In transit | Stars streaming, the day counting. A card can stop it | 2 |
| In orbit | The world, half the screen, beside what you know of it: DOCK, SCAN, LEAVE | 3 |
| The port | A still picture with one moving thing (a beacon that reflects local relay state): the market, the yard, the bar | 8 |
| A card | Collateral's card screen: a picture, words, two answers | Collateral |
| Cut scene theater | Illustrated 96 by 48 scene with one moving detail, TIA telemetry cues, and four lines of text for waypoints and endings | Last Spur Room 8 |
| The ship's log | Port 2 SaveKey / AtariVox full-state save (Last Spur Room 9 pattern) | Last Spur Room 9 |

### Controls

- **The stick and fire.** Everything can be done with them.
- **Fire in the jump** skips the rest of it, straight to the quadrant (Michael, 2026-12-08: the jump "might get annoying" after a while).
- **SELECT** steps the bridge's panes, or the chart's overlays.
- **RESET** goes back to the title.
- **The left difficulty switch** switches the picture between scanlines and flicker, at any time.
- **The keypad, on screen and in the hand.** Codes and amounts are keyed on a 12-key pad (mock-up 5). On screen, the stick moves over the keys and fire presses one, as on a phone. With Atari's 12-key controller in the second port, its keys press them directly. The controller is an option, never needed.

## The galaxy

### Quadrants

The galaxy is 16 by 16 quadrants, named by a letter and a number: A-1 at the top left, P-16 at the bottom right. Each quadrant's contents come from a generator:

- **Two bytes a quadrant:** quadrant q is the 16-bit shift register's state 8 × (q + 1) steps from the galaxy's seed. The register runs 65,535 steps before it repeats, so no two quadrants are alike. An 8-bit register repeats after 255 steps (`tools/mock2.py` shows A-1 and P-16 coming out alike).
- **The first byte:** the star (2 bits), how many worlds (0 to 3), a station (1 bit), a nebula (1 bit), how dangerous it is (2 bits).
- **The second byte:** one bit, with the first byte's nebula bit, makes a quarter of the quadrants nebulae. The rest is spare.
- **Each world:** its kind (farm, mine, yard, capital, outpost, free port, or barren rock), its tech level (1 to 8) and its name come from `mix` of the seed, the quadrant and the world's number, not from the quadrant's bytes.
- **Names:** two or three syllables from a table of 32, at most 8 letters.

Nothing about a generated quadrant is stored. Only what changes is kept in RAM: prices that drift, shortages, where the raiders are, what the player has done there.

### Written worlds

24 worlds are written by hand and placed at fixed codes (settled 2026-12-02). They are the islands in the generated sea, in three tiers:

| Tier | How many | What they are |
| --- | --- | --- |
| Ports | 6 to 8 | Named systems with people, trade and rank. Most of the spine's waypoints are here |
| Wild space | 10 to 12 | Few or no people: wrecks, dark beacons, raiders, salvage. The open world is here |
| The edge | 2 to 4 | The approach to the blind spot. Each is a clue, not a destination |

One rule: every world has one thing that can only be done there, a trade, a wreck or a person. No two are the same screen with a different name. Each costs a picture (about 300 bytes) and its cards.

### The seed

The galaxy is multi-seed (settled 2026-12-13). Every 16-bit seed deals a fresh sea of generated worlds while the 24 written worlds, 6 beacons and the blind spot stay anchored at their codes. Options defaults to the **canonical survey seed `$ACE1`**—the seed documented in the Astronomy Book (`docs/atlas.html`) and the Companion Almanac—so new players can use the books directly, or roll/enter any other seed to explore an unmapped galaxy. In the ROM, `PORTMAP`, the market-world list and names are built into RAM banks 4+ on new game / load rather than baked for `$ACE1`. SAIL AGAIN deals the same galaxy again.

## The powers

Two powers, and the independents between them (settled 2026-12-02):

- **The Concord.** The settled bloc. It runs the beacons, the ports and the ranks. It knows the blind spot is there and has sealed it on paper; it would rather nobody found out why.
- **The Drift.** The outer systems: raiders, dealers, the lawless. It seals nothing, and would raid the blind spot if it could get in.
- **The independents** are not a power. Dealers, scholars, the ghost of the cartographer: the texture between the two.

Rank is the Concord's, so the Concord is the gatekeeper on its side: the scholar of waypoint 5 needs Concord clearance, and Halcyon Yard is a Concord yard. Each Concord gate on the story has a Drift route as well (a Drift yard at Low Harbour, and a Drift reader at Saltmarch), so siding with the Drift never locks out the search (settled 2026-12-13). The Drift is why there are raiders. Reputation with each is kept apart, 2 bits each.

Because the Concord runs the beacons, the news is political. Concord space is lit, and its news is a day or two old. Drift space is dark, and its news is as old as the distance. The dark beacon of waypoint 4 was put out by the Concord, because it carried the blind spot's early signals into their news (see "The ship and ORRY"): lighting it defies them, and costs reputation with them.

## Time and travel

- **Days.** The game is turn-based, counted in days. Time passes only when the player acts: a jump, a wait, docking. Nothing happens while the player reads.
- **A jump** goes from one quadrant to another within the drive's range (4 quadrants at the start, 6 and 8 with upgrades). It costs fuel and days by distance. A longer course is a run of jumps the ship's computer plots, stopping at each quadrant on the way, as Collateral's autopilot idea had it.
- **In transit,** each day draws a coin: a card (a hail, a distress call, a drive fault, raiders, a beacon), or nothing. A card stops the course.
- **How old the news is.** A jump of n quadrants takes n days, and news of a quadrant n away is n days old, so what you see of where you are going is as old as the trip there. Across the galaxy that is up to 30 days; near a lit beacon, a day or two. You see the place as it is when you arrive. A long jump is a bet that the prices, the shortage and the quiet will still be there.
- **Within a quadrant,** the player chooses a world from the quadrant screen (the stick steps through the worlds and CHART, fire acts), goes into orbit, which costs nothing, and docks, which costs a day (settled 2026-12-08; it was half a day for orbit, but the game counts whole days).

## News at the speed of ships

Collateral's history and delay rules, at galaxy scale:

- What the player knows of a quadrant is the galaxy as it was `delay` days ago, where `delay` is the days a ship takes from there. Prices, shortages, raiders and quests posted are all seen at that age.
- **Relay beacons,** a few in the galaxy, carry news in a day when lit. Some are dark and can be repaired with parts.
- The chart's overlays show it: the danger, how old the news is, the market for a good, the beacons' reach.
- No history is stored, unlike Collateral's. Prices, shortages and raiders are `mix` of the seed, the place and the day, so the news is the same sum with an older day in it. Only the ship's own last 8 trades are kept, as they move prices. News is at most 30 days old.
- **What went wrong in Collateral, and why it does not here.** The delay rule worked. Selling news as cargo did not: it only paid if ports heard each other at half speed, and it was trade at half the pay (Collateral's decisions K). Here news is what you see, never cargo. The one bug, a lamp lit by a card leaving the delay map stale until the next turn, is a known pattern to design out: work the map out again whenever a beacon changes.

## Trade

- **Goods:** 4 to 6. **Open**: grain, ore, parts, medicine, luxuries, contraband (which the patrol fines).
- **Prices** by the world's kind and tech, drifting each day, with shortages that start and fade. A world's market is known at the delay.
- **A trade can lose** (Michael, 2026-12-08). The dearest a world asks for a good is above the least another pays, so a run on old news is a bet, not a sure thing. The price moves as a sale goes, a step every four units, down when selling and up when buying.
- **The hold**, credits and fuel as Collateral has them, with bigger numbers.
- **Amounts** in the port: the stick up and down changes how many, starting at the most that can be bought or all that is held; fire confirms (settled 2026-12-08). No keypad needed.

## The ship

Fuel, hull, shields, the hold, the drive's range, a scanner and a gun. Upgrades at yards.

## The cast

Three voices, and one-off people in ports and messages in wrecks (settled 2026-12-02):

- **You.**
- **ORRY, the robot.** The ship's mind, named for an orrery (settled 2026-12-02). It is the interface: the bridge's panes are its readings, its warnings are the HUD. It was the cartographer's copilot, and the player's ship was the cartographer's ship. It has been dormant since the player bought it, and the blind spot's nearness wakes it a little at a time. It knows more than it says, then says more as the waypoints are reached. At the end, it asks the player to choose. It cannot decide for them.
- **The dealer.** Not crew. A trader who has the torn log at waypoint 1, then turns up in three or four ports, each time with a new page and a new price. Neither good nor bad: the pages are goods like any other.

The ending is then not a fact about the universe but a question from someone: the robot, who was there.

## Goals and progression

The game is an open world: the player chooses what to do next, and the galaxy answers. The goals, from the open-world games that do this well:

- **The main story: a search.** Something is lost in the galaxy (see "The main story": recommended, a cartographer and the sector they sealed). Clues lie in the written worlds and in side quests. The player can follow them now or leave them for later; nothing forces the pace.
- **Exploration and discovery.** The galaxy starts uncharted: the chart shows only the quadrants seen. Visiting one charts it. Repairing a relay beacon charts the quadrants round it and brings their news faster, as a tower does in many open-world games. Hidden things wait in generated quadrants: derelicts, lost probes, a signal, a quiet world. A count shows what is charted.
- **Rank.** Experience comes from deliveries, quests, discoveries and fights won. Rank rises with it, from Rookie up through perhaps six ranks. A higher rank opens better quests, bigger pay and some ports.
- **Reputation, apart from rank.** With the two powers, the Concord and the Drift (see "The powers"). Help one and the other may close its ports or send raiders. Rank is what you can do; reputation is who will let you.
- **The ship as gear.** Upgrades open the galaxy: a longer jump range reaches the far quadrants, shields cross a dangerous nebula, a scanner finds what is hidden. The map has places you cannot reach yet, and that is the pull to come back.
- **Side quests.** Take a traveller, carry a crate, find a ship, escort a convoy, catch a bounty. Some carry a clue to the main story. Pool quests (made from a pattern and the quadrant's bytes) never run out; written ones are told once.
- **The player's own goals.** Chart the whole galaxy, reach the top rank, get rich, light every beacon, finish the search fast. The ending screen shows these, as Collateral's shows the seed.

What the cartridge keeps for all this: rank and experience (a byte), reputation (2 bits a power), story flags, and which regions are charted (16 regions of 4 by 4 quadrants, a bit each, so the log can hold it).

## Quests and people

- **Cards.** Collateral's deck format and compiler: conditions, two answers, effects, the proof that every card can be shown and every story can end. Decisions 30's world effects come with it: a card can set raiders on a quadrant, start a shortage, light a beacon.
- **Bars.** Each station and written world has a bar. Its people offer work: carry a crate, find a ship, take a passenger, carry a dispatch. The work is a card; finishing it is another card, where the condition says.
- **Story lines.** Four to six that cross the galaxy and end in endings, as Collateral's do.
- **Flags.** 24 to 32 story flags, kept in the log, as many as the deck uses.

## Fighting

Fights are cards (settled 2026-12-02). Raiders pull the ship out of a jump, wait in a dangerous quadrant, or a quest sends the ship after them. The card shows them and offers the answers: pay them off, run (it costs fuel, and the drive decides whether it works), or fight. A fight is settled by the coin, weighted by the gun, the shields, rank and the raiders' strength. It costs hull, and pays a bounty, salvage and experience. A good reputation with the raiders' power, or a high enough rank, can end it before it starts. There is no fight screen; mock-up 9 is dropped.

## The main story

**The Cartographer's Ghost, with The Last Beacon's followers as wrecks** (settled 2026-12-02). Michael's outline: every chart in the galaxy has one sector missing, a blind spot no navigator enters. A cartographer mapped it decades ago and never came back. The player finds the log and follows the route. Inside is something that answers any signal sent into it with a reply from the future. The cartographer learned how things end, and sealed the sector shut.

Why this one, of the five:

- **The mystery is the map.** The blind spot is on the chart from the first minute: a dark patch the chart cannot fill, in the middle of everything the player charts round it. Nothing has to be explained to make the player wonder.
- **It turns the game's own rule inside out.** Everywhere else, news is old: as old as the trip it took. The blind spot is the one place news comes from ahead. The rule the player has lived with all game becomes the clue. This is the move Outer Wilds makes with its loop.
- **The open world is the trail.** Charting, beacons, the scanner and the jump range are how the waypoints are reached, so the side content is the way in, not a detour.
- **It ends in a choice, and cards are choices.** Open the sector, or seal it again, as the cartographer did.
- **It costs no new pictures.** The blind spot on the chart is noise, which the 2600 does well.

From The Last Beacon it takes the people who followed the route before: derelicts in generated quadrants at fixed codes, each with a page of the log or a last message. They are discoveries for the exploring player and warnings for the one following the story.

### The ship and ORRY

Settled 2026-12-02. The story's joints, so that nothing contradicts:

- **The cartographer stayed inside.** Having heard the reply, they sealed the sector from within and sent the ship out empty, on its own drive.
- **The seal is the cartographer, and the key is the ship.** From inside, the cartographer drowns any signal sent in, so nothing gets its reply. What comes out is not drowned, and it arrives a day before it was sent: the cartographer's warning, the buoy at Quiet, the last words of any ship that got close. That is why the blind spot seems to answer from ahead, and why the second follower's last message is dated tomorrow. Only the cartographer's own ship, with its copilot, is let back in. That is why every follower died at the edge, and why the player, without knowing it, is the one who can enter.
- **The signal is a warning, read as a lure.** The cartographer's voice, saying keep out. It arrives dated tomorrow, so the followers heard a distress call, or an invitation, and came. It brings the player too.
- **The cartographer wants to be relieved.** Holding the seal is a vigil, and nobody can keep it for ever. The cartographer could have scuttled the ship, and did not: they sent it out with ORRY told to forget, so that the only one who could come back is someone who followed the whole trail.
- **Why Lantern Reach is dark.** The beacon nearest the blind spot relayed its early signals into the news. For a few weeks the Concord's news came from tomorrow: prices before they moved, raids before they happened. Fortunes were made, then came a panic. The Concord put the beacon out and called the sector a hazard to navigation. It hides why because it shows that the news, the root of its power, can be broken.
- **ORRY was told to forget,** so that nobody could use it as the key. It holds back because it does not remember yet. The blind spot's nearness brings its memory back, waypoint by waypoint.
- **The ship came out wiped.** No registry, no name, its mind asleep. A Drift yard found it adrift, refitted it and sold it cheap: a suspiciously good first ship for a rookie. The Concord never knew which ship it was.
- **The yard stripped the log and sold it.** That is why the dealer has it, torn, and why its pages are scattered across the ports.
- **Ghost, or not.** Whether the cartographer is alive inside, out of time, or only a voice that keeps warning, the game never says.

### The spine, a sketch

Six to eight waypoints, not a quest log. Each is a written world or a fixed derelict, and each needs something the open world gives:

1. **The log.** A dealer in old charts has the cartographer's log, torn. Where the game starts, or near it.
2. **The last port.** The world where the cartographer last took on fuel. Someone there remembers.
3. **The first follower.** A derelict in a dangerous quadrant. Needs shields, or nerve.
4. **The dark beacon.** The beacon nearest the blind spot has been out for years. Relit, it shows the edge of the blind spot on the chart.
5. **The reader.** A scholar who can read the log's last pages, but only for a captain of rank.
6. **The second follower.** Further in. Its last message is dated tomorrow.
7. **The edge.** Needs the strongest drive: near the blind spot the drowned signal drags on a ship's drive, and ORRY will not make the approach without it. It is the drive's power, not its range.
8. **Inside.** The reply. The choice: seal it, and stay inside as the new seal while the ship goes out empty with ORRY, as it did before; or open it, and the whole galaxy hears tomorrow's news.

The other four, briefly. **The Last Beacon** is the strong second: a courier, a signal, an invitation, and a choice to plant or bury. It fits beacons and signals as well, but its blind spot is a point, not a hole in the map. **The Missing Crew** needs a place where time misbehaves, which is hard to show in 24-character lines. **The Frequency** ends bleakly and leaves the player little to decide. **The Inheritance** risks telling the player that everything they explored was a test, which can make the exploring feel hollow afterwards.

## The ship's log

Settled 2026-12-13: **SaveKey / AtariVox only for now** (the 28-character joystick password is dropped).

- **Port 2 SaveKey / AtariVox:** saves the full game state—seed, ship, credits, fuel, hull, upgrades, hold, active jobs, trade impacts, rank, reputation, story flags, lit beacons and charted quadrants—in 4-byte VBLANK chunks using the 24LC256 I2C driver proven in Last Spur.
- **Emulators:** Stella, Gopher2600 and MiSTer emulate a virtual SaveKey in Port 2 automatically, with no extra hardware.
- If bare-console (no-SaveKey) saves are ever wanted later, `model/log.py` already defines the 136-bit / 28-character password codec and can be revisited without changing the game rules.

## The machine

- **A 3E cartridge of 64K** (revised 2026-12-13 from 32K): 32 slices of 2K, and RAM in banks of 1K, pure 6507 with no coprocessor. Same mapper and hardware support (Harmony, UnoCart, PlusCart, Stella) as 32K, proven end-to-end in Last Spur. M0–M4 used 11 slices and the fixed one (leaving 4 empty slices in 32K), while Title/Options, the Bridge, M5 cards, M6 cut scenes, audio and the log need 8 to 12 more slices. Expanding to 64K before M5 avoids cramping the writing or splitting rooms under pressure, and lets logic and text live in paired slices.
- **The lab kit,** vendored as Collateral does it, and Collateral's own code where it fits: the text, the card room and deck compiler, the delay, the log, the sound.
- **New code:** the starfield and tunnel, the quadrant generator and its view, the planet beside text, a still picture with one moving thing.

## M0: three test ROMs first

Each answers whether a screen can be done, judged by eye on Stella and on a television:

1. **The jump.** Stars streaming out from the middle, then rings of cycling colour, then the flash, at 60 frames a second. Missiles and the ball for the stars. **Done 2026-12-02** (`m0/jump/`): Michael chose the grey rings, "still has the darkness of space feel as you travel", over the rainbow, a grid and rays.
2. **A generated quadrant.** Walk the 16 by 16 galaxy with the stick, a jump animation between, each quadrant drawn from its two bytes. **Done 2026-12-02** (`m0/galaxy/`): the ROM matches the model jump by jump, every frame 262 lines. Michael: the jump "feels good", the quadrants "feel different enough", and the playfield letters are good enough.
3. **A world beside text.** A banded disc half the screen wide, with 12 columns of text beside it. **Built 2026-12-02** (`m0/orbit/`): text on the left (the 48-dot trick, a row every second line), the world on the right (the playfield, its mirror drawn in black), every frame 262 lines. **Done**: Michael, "looks good". The world is still for now; see "A world that moves" under M0.

### A world that moves

The test's world is still. On this machine a banded world cannot turn the way a globe does: each line has one colour, so there is nothing to slide across it. What fits in the lines' few spare cycles, to choose from when the screen is built:

- **Bands that drift:** the colour table read from a slowly changing offset, so the bands creep up or down, like weather.
- **A moon:** a missile crossing in front of the world and behind it (hidden while it is behind), once a few seconds.
- **A light that pulses:** a city or a beacon on the dark side, a few dots that come and go.

All three, and still, one to a world by its kind (settled 2026-12-06).

## Milestones

| | What | Done when |
| --- | --- | --- |
| M0 | The three test ROMs | Michael has judged them by eye |
| M1 | The model | Python plays whole games: the generator, travel, news, trade, raiders, the log. Measures say the goal can be reached, and how long a game takes. **Done 2026-12-02**: 500/500, median 106 days; since trades can lose (2026-12-08): 497/500, median 138 days; since Pass 2 (Drift routes, scanner, Cinder relighting, Lantern Reach early news): 492/500, median 152 days (see `model/README.md`) |
| M2 | The galaxy | The chart, the jump and the quadrant screen in the ROM, matching the model |
| M3 | Worlds and ports | Orbit (drifting bands, pulsing light, orbiting moon), docking, trade, the yard, and the jobs board, matching the model. **Built 2026-12-13** |
| M4 | News | The delay and the beacons in the ROM. **Built 2026-12-12**: the news and market overlays; lighting the dark beacons and Lantern Reach's early news moved to M6, raiders as heard to M5 |
| M5 | People | Port Hub (Concourse, Exchange, Services/Yard, Bar with four scenes), Orbit SCAN, bars & rumours, story contacts, dynamic bar confrontations, raiders as cards, rank and reputation. **Built 2026-12-22** |
| M6 | The search | Illustrated 96×48 cut scenes for wild/edge waypoints, dark beacon relighting (`CINDER`, early & story `LANTERN REACH`), unsealing & entering the Blind Spot (`M-4..N-5`), and both endings (`SEAL` and `OPEN`) with voyage summary. **Built 2026-12-29** |
| M7 | Finish | Illustrated 96×40 Title banner & in-game Options (seed, display, sound), pure TIA 2-channel audio (`SL_AUDIO`), Port 2 SaveKey / AtariVox full-state save/load (`SL_SAVE`, `$3100..$317F`), 11 one-time wild-site rewards, Emergency Tow / Stranded handling, Companion Pack (`MANUAL.md`, `COMPANION-BOOK.md`, `HINT-BOOK.md`, `STRATEGY-GUIDE.md`, `MAKING-OF.md`), and refreshed `trailerwright` trailer. **Built 2026-12-30** (`test_m7.py`; 12/12 ROM suites pass at 262 lines) |

## How it is tested

As Collateral: the Python model is the reference, and the tests drive the ROM beside it, checking the state, the screen and every frame's 262 lines. The deck compiler proves the cards. A test walks every quadrant and checks the generator against the model.

## Settled (2026-12-02)

- **The goal:** a search, with side quests that give clues, experience and rank (Rookie upward), and reputation apart from rank. An open world.
- **The setting:** a new galaxy.
- **The cast:** you, the robot (the cartographer's copilot, the interface) and the dealer. No crew beyond.
- **The powers:** the Concord and the Drift, and the independents between.
- **The worlds:** 24 in three tiers, ports, wild space and the edge, each with one thing only it has.
- **The log:** 28 characters, seven groups of four, for a cartridge on a console (2026-12-08; it was 52 digits).
- **The keypad:** an option. On screen, the stick presses its keys, as on a phone, for codes and amounts.
- **Fights:** cards.
- **The name:** Long Haul.
- **The story:** The Cartographer's Ghost, with the followers as wrecks; the cartographer stayed inside and is the seal, the ship is the key (see "The ship and ORRY").
- **The robot:** ORRY.
- **The jump:** the stars part and stream out as the star shrinks away, a second of deep space with nothing in the middle, a flash, then the stars slow as the new star grows to its size (Michael, 2026-12-02, in test ROM 2, after choosing the grey rings in test ROM 1 and then preferring none). The rings were kept for a jump that is not ordinary: since 2026-12-30 they are the jump into the Blind Spot.

## Settled (2026-12-03)

- **Finding a world, three ways, none forced** (Michael): the chart colours by the price heard for a good; jobs and story clues mark their destination on the chart; and a player may ignore both and roam. The simulation's two captains are the first and third: the trader never follows the story and still ends rich.
- **The chart opens as the galaxy is discovered.** It starts with the Concord's quadrants. A jump charts the quadrant it lands in; a lit beacon charts the quadrants round it; and a card may chart a quadrant or reveal a world, a rumour or a derelict's log. The model has the first two; the third is a card effect for the deck (M5).
- **The zoom is screens, not a continuous one:** the galaxy chart (all 256 quadrants), the quadrant (its star and up to three worlds), and orbit (M3).
- **No printed chart:** the sea changes with the seed. The Astronomy Book is the reference (`tools/atlas.py` writes `docs/atlas.html` for any seed).

## Settled (2026-12-06)

- **Each world moves in its own way in orbit** (Michael). The four of "A world that moves", chosen by the world's kind, so the motion says something about the place: bands that drift for farms and gas giants (weather), a light that pulses for capitals and yards (cities on the dark side), a moon for free ports and outposts, and still for mines, dead rocks and most of wild space. A generated world's motion comes from its bytes, so the same world always looks the same. The 24 written worlds are chosen by hand (Lantern Reach pulses like its beacon; Hollow and Marrow are still). The moon needs a test first: in the orbit kernel both players are set to three copies for the text, so a missile would show three times in the text's colour, and the ball takes the world's band colour, so it shows against space but not against the world.
- **A manual, poster or web page may go with the cartridge, but the game never needs one** (Michael). Whatever they show, the game shows too. A poster shows only what is the same in every galaxy: the written worlds and their codes, the beacons, the line between the Concord and the Drift. It does not mark the blind spot or the waypoints, which would spoil the search: Concord space and the written ports, and the rest left uncharted.
- **The story's four joints** (Michael, from the audit of 2026-12-06; written into "The ship and ORRY" and "The spine"):
  - **In is drowned, out is early.** The seal drowns what is sent in; what comes out arrives a day before it was sent.
  - **The cartographer wants to be relieved.** That is why the ship, the key, was sent out and not scuttled, and it gives the endings their cost: seal means taking the cartographer's place, open means letting tomorrow out.
  - **Lantern Reach carried tomorrow's news.** That is why the Concord put it out. Relit, it brings early news back to the quadrants round it: their news reads a day ahead (a negative age on the chart). Capped to the beacon's reach and one day only, so traders cannot farm it (built in M6).
  - **The edge needs the strongest drive** for its power, not its range. No change to the model.

## Settled (2026-12-08)

- **The ship's log is 28 characters** (see "The ship's log").
- **A trade can lose, and the jump can be skipped** (see "Trade" and "Controls").
- **M3's controls** (Michael, "yes", to the recommendations): the stick picks a world on the quadrant screen, orbit is free and docking a day, and the stick sets amounts in the port (see "Time and travel" and "Trade").
- **The chart speaks in colour and a dot** (Michael: "use colour to communicate information as well as the card"; the player learns it by looking, or reads the two lines under the cursor). A quadrant on the chart is 9 dots by 7 lines, too small for a glyph, and each line can switch between three colours only. So a square has three levels of colour and a dot:
  - **The colour answers the overlay's question,** and SELECT steps the question. Black is always uncharted.

    | Overlay | Bright | Dim | When |
    | --- | --- | --- | --- |
    | In reach | A jump the drive and fuel allow | Charted, out of reach | M2, built |
    | Danger | Wild | Calm | M2, built |
    | Market | Pays well, as heard, for what is in the hold | Does not | M4, built |
    | News age | A day or two old | Older | M4, built |

  - **The dot marks a port,** somewhere to dock and refuel, on every overlay: fuel is what decides where a ship can go and come back from. In M2 it marked charted, which the colour already shows; since M3 (2026-12-08) it marks a charted quadrant with a world that has a market, 158 of the 256 in the cartridge's galaxy.
  - **The two lines under the cursor are the detail:** the place, its danger, the jump; from M3 the prices as heard and how old they are.
  - Glyphs, if the squares prove too small, belong to the sector map (open question 3).

## Settled (2026-12-13)

Revisited after the M4 audit and Last Spur's completion (M0–M7), to give Long Haul the same open-world discoverability and cartridge headroom while keeping its own identity (turn-based days, news at ship speed, tactical card encounters, multi-overlay chart):

- **64K 3E cartridge (`SLICES = 32`), split logic/text slices, and fixed-slice cleanup.** Free ~200 B in the fixed slice, reclaim the 8 unused multiply ZP bytes (`pSL..pDH`) when `KIT_NO_MULTIPLY = 1`, enforce strict ZP ceiling checks, and move M5/M6 state into RAM bank 4+.
- **Fix M3/M4 bugs before M5:** initialize `TAKEN_P` to `$FFFF` (fixes period-0 job retake and `A-1` board), check `GalBlindQ` before `StCharted` so `SEALED` is reachable, display real max fuel (`SH_TANK`) on the chart, hide or mark maxed/unaffordable upgrades in port, and show a `SCANNING` cue on the market overlay (skipping scan when the hold is empty).
- **Title, Options & Seed, and live Display Toggle:** add a Title screen and Options screen with seed selection (defaulting to canonical survey seed `$ACE1`, or roll/enter any 16-bit seed), `RESUME`, `LOAD` (SaveKey / AtariVox), and joystick `SCANLINES / FLICKER` toggle synced with the left difficulty switch (Last Spur Rooms 0–1).
- **True multi-seed galaxies with canonical survey seed `$ACE1`:** the ROM builds `PORTMAP`, job market-world tables, and market-overlay tables into RAM bank 4+ on new game / load instead of baking `$ACE1` into ROM. The Astronomy Book (`docs/atlas.html`) and Companion Almanac document `$ACE1` (stating up front to select `$ACE1` if using the books, while keeping all 65,535 other seeds open to explore).
- **The Bridge (Ship Status room):** reachable from the chart/quadrant without docking. Shows credits, fuel/max, hull, hold, upgrades, rank, reputation, active jobs (destination codes and due days), and ORRY's current 1-line lead.
- **Open-world discoverability:**
  - **Visible Blind Spot from minute one:** `M-4..N-5` is visually distinct on the chart from turn 1 and reads `SEALED` under the cursor.
  - **Chart signposting:** distinguish active job destinations, known beacons (lit vs dark on the News overlay), and discovered rumour/story sites.
  - **Bar rumours:** port bars offer a low-cost rumour/intercept that pins an undiscovered written wild-space world, derelict, or dark beacon onto the chart (Last Spur's `CARD_RUMOR` pattern).
  - **Scanner has a real job:** `SCAN` in orbit (upgraded by the scanner) reveals a world's kind, tech, and heard prices before spending a day docking, and detects hidden derelicts/signals in wild space.
  - **Soft-gated exploration:** visiting wild-space waypoints (`MARROW`, `LANTERN REACH`, `CINDER`, `THRESHOLD`) early triggers an ORRY reading/hint instead of silence, and dark beacons (`L-6`, `A-11`) can be relit whenever the ship carries 2 parts.
  - **Dual Concord / Drift story routes:** `LOW HARBOUR` (`B-3`) becomes a true Drift yard (selling drives and shields), and a Drift reader (`SALTMARCH` / `LOW HARBOUR`) offers an alternate path for waypoint 5 so Drift captains are never soft-locked.
- **Illustrated 96 by 48 cut scenes for waypoints and endings:** reuse the 96 by 80 lab-kit mode (zero new kernel) for the 8 spine waypoints and both endings, each with one animated detail and TIA telemetry cues (Last Spur Room 8 pattern).
- **Port 2 SaveKey / AtariVox only (password dropped for now):** reuse Last Spur's VBLANK-chunked I2C SaveKey driver for full-state saves (cargo, jobs, charted map, impacts); works natively in Stella, Gopher2600, MiSTer, and real consoles with a SaveKey or AtariVox.
- **Diegetic port beacon & dedicated TIA audio slice (`SL_AUDIO`):** the port picture's blinking beacon reflects local relay state (lit Concord, dark Drift, or relit Lantern Reach), and a dedicated 2K audio slice handles warp, docking, beacon, and ORRY telemetry cues.
- **M7 companion pack:** `MANUAL.md` (with *"Your First Ten Days Out of Tollgate"*), spoiler-free in-world `COMPANION-BOOK.md` (*The Concord Shipping Almanac & Beacon Registry*), and progressive `HINT-BOOK.md` voiced by ORRY.

## Settled (2026-12-22)

- **Keep Long Haul's Chart -> Jump -> Quadrant -> Orbit travel loop; reshape Port into a 4-place Station Hub** (Michael, 2026-12-22): travel stays strategic across the 16 by 16 chart rather than a Last Spur horizon ride, while docking enters a Concourse with four distinct 96 by 64 scenes (`EXCHANGE`, `SERVICES`/`YARD`, `BAR`, `LAUNCH`) and animated details (including a diegetic Concourse relay beacon), plus `SELECT` in port to jump straight back to the chart.
- **Raiders as tactical cards first; story-linked bar confrontations** (Michael, 2026-12-22): raiders resolve via the card room (`PAY` or `FIGHT` matching `model/game.py`), and bars feature story contacts (Dealer, Ninefold witness, Concord Scholar, Saltmarch Drift Reader), rumours (30 CR to pin wild-space sites onto the chart), and dynamic confrontations (Drift standoff, Concord marshal check, spacer's dice wager, salvage pilot) that feed reputation, credits, XP, and chart discovery.

## Settled (2026-12-30)

Michael asked for an audit, and then for all seven things it suggested.

- **A new game comes up by itself.** The words `CHARTING THE GALAXY` show while the 256 quadrants are dealt, under three seconds, where it was an empty screen for six or seven.
- **`HOW TO PLAY` on the title:** the rules on one page, and Down shows a code that opens the manual on a phone.
- **The jump:** the star left behind shrinks as it should, and the jump into the Blind Spot is the grey rings.
- **The Exchange** opens on something to buy when nothing aboard sells there.
- **The voyage report.** The ship keeps a ledger in RAM banks 7 and 8 (`rom/src/log.inc`): 128 stops, and eleven accounts. A code on the television carries it to a page at `reports.retroverse.studio/long-haul`. It comes up at every ending, from `REPORT` on the bridge, and from `VOYAGE REPORT` on the title until the next voyage. `rom/tools/report.py` is the reference and says what each bit is. The page needs the galaxy's names and rules, so when those change the report needs a new edition (`report.py check`, part of `make test`).

## Open questions

1. **The words inside:** what the reply says, and the two endings' text (open or seal, as settled), written with the deck.
2. **Names:** the 24 worlds, the dealer, the cartographer.
3. **A sector map:** 16 quadrants with each world as a dot (mock-up 1), between the chart and the quadrant, once trading exists, if the chart's cells prove small.
