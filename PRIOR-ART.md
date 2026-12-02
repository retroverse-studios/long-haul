# Prior art and inspiration

Long Haul combines ideas from earlier games into an open world on the Atari 2600. This file names those games, says what Long Haul takes from each and what it does differently, and says what we claim is new and what we do not. Written 2026-12-02 from Michael's research and ours. It should be updated whenever a new precedent turns up.

**How we borrow.** Ideas and mechanics, credited here. No code, names, text, art or maps from these games. Two of the sources are open (Space Trader under the GPL, TWClone under GPL-2.0); we have not used their code, and would only do so under their licences.

## On the Atari 2600

The galactic chart, the warp between quadrants and docking are not new on this console. Long Haul shares them with these games:

| Game | Year | What it shares with Long Haul | What is different here |
| --- | --- | --- | --- |
| Stellar Track (Atari for Sears) | 1981 | A text-based Star Trek on the 2600. A 6 by 6 galaxy map that starts empty and fills in as quadrants are scanned. The closest precedent for charting, and for a bridge made of text | Charting here also lights beacons and makes the news fresher. The galaxy is generated, 16 by 16, and traded in |
| Star Raiders (Atari, 2600 port) | 1982 | A galactic chart and hyperwarp between sectors. Played with the 12-key Video Touch Pad | No trade, no news. The fight is real time there, a card here |
| Starmaster (Activision) | 1982 | A galactic chart, warp, and docking at starbases | The same |
| Phaser Patrol (Arcadia/Starpath, Supercharger) | 1982 | A 6 by 6 sector map, mostly unknown at the start, for mystery. The left difficulty switch flips between map and combat | Exploration is the game here, not a backdrop to combat |
| Solaris (Atari) | 1986 | Hyperwarp from quadrant to quadrant; a quadrant can turn hostile | The same |
| Pitfall! (Activision, David Crane) | 1982 | Not a space game: the technique. 255 screens made by an 8-bit shift register, nothing stored. Long Haul's quadrants are made the same way | A galaxy instead of a jungle, and 16 bits so no two quadrants repeat |

**Homebrew.** More than a hundred 2600 homebrews have been released since 1995. We found no space trader with a generated galaxy among them.

**The AtariAge thread "Elite on Atari VCS 2600"** (July 2022 to February 2024; Michael read it). No game was built. It began with a fan-made advert for Elite on the 2600 "from 1978", which its poster knew to be a fake (Elite came out in 1984). What the thread does hold:

- Thomas Jentzsch made an Elite graphics demo for the 2600 more than a decade earlier: impressive, but slow, as the 6507 spends most of its time drawing. Darrell Spice, Jr. (SpiceWare) said a full Elite could be done with the Harmony's ARM chip as a coprocessor.
- In January 2024, Living Room Arcade suggested Elite as menu choices: at a starbase (cantina, library, repairs, parts, cargo, leave) and on the way, when a pirate comes (ignore, hail, outrun, evade, hide in a nebula, attack). That is close to Long Haul's cards for encounters and its ports. In February 2024 they suggested a 2D Elite over many screens, perhaps 8 by 8.
- Ian Bell's Text Elite, the trading alone in text, came up as the precedent for that.

So the idea of Elite's sandbox on the 2600, played through choices rather than 3D, has been suggested in public, and we credit that thread for it. Long Haul arrived at cards from Collateral, not from the thread, but the thread was there first. It also shows people want such a game.

## Beyond the 2600

| Source | What Long Haul takes |
| --- | --- |
| Star Trader (Dave Kaufman, People's Computer Company, 1974) | The space trading game itself: a map of star systems, buy low, sell high |
| The Star Trek text games (from 1971, and BSD's `trek`) | The bridge: a quadrant map beside a status block, in one colour |
| Free Trader (Avalon Hill) | A lone merchant against the galaxy, with no safety net |
| Elite (Ian Bell and David Braben, 1984) | A galaxy made from a seed, never stored; trading, rank. Its algorithm is documented at bbcelite.com |
| Text Elite (Ian Bell) | Elite's trading alone, in text: the sandbox without the 3D |
| Trade Wars (from 1984) | Numbered sectors, ports that buy and sell, a ship's computer that plots the course |
| SunDog: Frozen Legacy (FTL, 1984) | Planets, trade, the ship's panels |
| Starflight (1986) and Star Control II (1992) | The mystery is the map: each system visited is a clue |
| Space Trader (Pieter Spronck, Palm OS, 2000) | The pocket trader: a fuel range, police, pirates, a ship to improve |
| Open-world games (Assassin's Creed, Far Cry and others) | The tower that reveals the map round it, which is what lighting a beacon does here; a main story that waits; side quests; hand-made places in a large world |
| Outer Wilds (2019) | The ending that changes the meaning of everything the player saw before |
| Collateral (Retroverse, 2026) | Our own: news at the speed of ships, the cards and their compiler, the ship's log as a password, the sound. Long Haul is its sequel in method if not in setting |

## What is new, as far as we know

1. **News at the speed of ships, across a galaxy.** What the player knows of a quadrant is as old as the trip from it, and a long course is a bet on old news. Collateral had it on an 8 by 8 map. Elsewhere we found only discussion of slow communication in 4X design forums, and a design paper for a blockchain space game (The Corporate Wars) with an "outdated information model". We found no game that builds trading round it. A search cannot prove a negative.
2. **Charting that brings the news closer.** Stellar Track and Phaser Patrol fill in the map as you go. Here, lighting a beacon also makes the news from round it fresher, so exploring changes what the player knows, not only what they can see.
3. **The blind spot.** In a galaxy where all news is old, the one sector that answers with news from ahead. The game's own rule becomes the mystery. We found no precedent.
4. **On the 2600:** a space trader with a generated galaxy, written worlds, quests and a password. The Elite thread suggested the sandbox as choices; nobody built it that we know of.

## What we do not claim

That Long Haul is the first space game, the first with a galactic chart, warp, docking or a seeded galaxy, or the first trader. Each of those has the precedents above.

## Before saying "first"

- Search AtariAge's 2600 homebrew list and its "In Development" page for trading games.
- Ask on AtariAge once there is something to show.

## Sources

- [Stellar Track (Wikipedia)](https://en.wikipedia.org/wiki/Stellar_Track), [Stellar Track (AtariProtos)](https://www.atariprotos.com/2600/software/stellartrack/stellartrack.htm)
- [Star Raiders (Wikipedia)](https://en.wikipedia.org/wiki/Star_Raiders)
- [Starmaster (Wikipedia)](https://en.wikipedia.org/wiki/Starmaster)
- [Phaser Patrol (Wikipedia)](https://en.wikipedia.org/wiki/Phaser_Patrol), [Phaser Patrol (MobyGames)](https://www.mobygames.com/game/13550)
- [Solaris (Wikipedia)](https://en.wikipedia.org/wiki/Solaris_(video_game))
- [Atari 2600 homebrew (Wikipedia)](https://en.wikipedia.com/wiki/Batari_Basic), [Elite on Atari VCS 2600 (AtariAge, 2022-2024)](https://forums.atariage.com/topic/338427-elite-on-atari-vcs-2600/)
- [Star Trader (Wikipedia)](https://en.wikipedia.org/wiki/Star_Trader), [Trade Wars (Break Into Chat)](https://breakintochat.com/wiki/Trade_Wars)
- [Elite's galaxy and system seeds (bbcelite.com)](https://elite.bbcelite.com/deep_dives/galaxy_and_system_seeds.html)
- [Space Trader source (spronck.net)](https://www.spronck.net/spacetrader/STDownload.html), [TWClone](https://twclone.sourceforge.net)
- [SunDog: Frozen Legacy (Wikipedia)](https://Www.wikipedia.org/wiki/SunDog:_Frozen_Legacy)
- [BSD trek(6)](https://man.netbsd.org/NetBSD-10.1/trek.6)
- [Communication ranges in 4X games (GameDev.net)](https://www.gamedev.net/topic/634409-4x-game-communication-ranges/?page=2), [The Corporate Wars: outdated information model](https://arw.gitbook.io/tcw-whitepaper/technologies/solana-network/outdated-information-model)
