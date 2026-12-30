# LONG HAUL — Captain's Strategy Guide & Worked Voyages

*How the prices work, two ways to deal with raiders, and three voyages flown to the game's own rules on seed `$ACE1`*

**Part One has no spoilers.** It is about trade, ships and raiders. **Part Two gives the story away:** where its places are, what each one needs, and a whole voyage along the trail. Part Two begins with a warning, and nothing before it depends on it.

*For controls and setup, see [`MANUAL.md`](MANUAL.md). For the sector reference, without spoilers, see [`COMPANION-BOOK.md`](COMPANION-BOOK.md). For story hints a step at a time, see [`HINT-BOOK.md`](HINT-BOOK.md).*

---

## 1. How the Economy Really Works

Every market price in *Long Haul* is whole-number arithmetic driven by four forces:

1. **World Kind & Tech Level (`1–8`):** Each of the six world kinds produces certain goods cheaply and buys others at a premium. Higher-tech worlds (Capitals like Tollgate `T7` and Meridian `T8`, Yards like Halcyon `T7`) sell **Medicine** and **Luxuries** cheaply; lower-tech worlds (Farms, Mines, Outposts, Free Ports) pay high margins for them and sell **Grain** and **Ore** cheaply.
2. **Slow Price Drift:** Every world's prices drift over a multi-week wave. A market that paid 95 CR for Medicine last week may dip toward 70 CR ten days later.
3. **Your Own Price Impact (8 Days):** The cartridge remembers your last **8 trades**. Selling a full hold at a port depresses that good's price there for 8 days; buying out a market drives it up. Rotate between 3–4 ports rather than ping-ponging two neighbours.
4. **News Delay (`NEWS` & `MARKET` Overlays):** The `MARKET` overlay never lies — it shows the **exact price** that port had on `day - news_delay`. Inside the Concord Core (`news_delay` 0–2 days), a yellow square on `MARKET` is almost guaranteed cash. Ten quadrants into the Drift (`news_delay` 10 days), the wave may already have crested before you arrive.

### Reading the Market Overlay Like a Pro
- **Yellow quadrant** = a buyer pays more than **25% above usual base price** (roughly the top fifth of all buyers for whatever sits in your hold).
- **Empty hold shortcut:** Switching to `MARKET` with an empty hold skips the scan instantly — buy first, *then* flip to `MARKET` to pick your destination.
- **Scanner (`400 CR`):** Once fitted at Halcyon Yard (`F-6`) or Low Harbour (`B-3`), **Orbit `SCAN`** shows a world's live prices today at **0 days and 0 fuel** before you spend a day docking. On deep Drift runs where news is 8–15 days stale, one orbital scan saves you from docking into a crashed market.

---

## 2. What to Buy, and When

1. **Days 1–15:** Trade **Medicine** and **Parts** near Tollgate until you have about **1,500 CR**. Pair every leg with a Bar **Job** going the same way.
2. **First refits:** Buy **Hold 1 (`300 CR`)** and **Tank 1 (`300 CR`)** at any yard of tech 5 or more. A hold of 30 carries half as much again on every trip, and a tank of 30 crosses the Drift without a detour for fuel.
3. **Raiders:** Choose guns or friends. The next section compares them.
4. **Range:** **Halcyon Yard (`F-6`)** and **Low Harbour (`B-3`)** fit **Drive 1 (`900 CR`)**, **Drive 2 (`1,800 CR`)** and the **Scanner (`400 CR`)**.

## 3. Raiders: Guns or Friends

Until you have done something about raiders, **pay them**: `40 CR` for each point of strength.

### The Gunship
**Shield 3** costs `1,500 CR` in all and **Gun 3** costs `1,200 CR`. A fight won pays `30 CR` and `5 XP` for each point of strength. These are the odds for a **Captain** with both:

| Raiders | You win | If you lose |
| --- | --- | --- |
| Strength 1 | 94% | 1 hull |
| Strength 2 | 84% | 3 hull |
| Strength 3 | 61% | 6 hull |

### The Drift Diplomat
At **Drift reputation 3** raiders let your ship pass, always, whatever you carry. You start at 1, so you need two more, and the bars are where you get them. **`TALK`** is free, and there is someone new at each port each day.

- **In a Drift bar** (more than 4 quadrants from Tollgate), half the time it is a **standoff**. Choose **`BUY A ROUND`**. It costs `25 CR` and always gives **+1 Drift**. Standing your ground gives the same if you win, and costs 2 hull if you lose.
- **In a Concord bar**, half the time it is a **marshal**. **`SLIP OUT BACK`** gives **+1 Drift** and takes **1 from the Concord**. You start with 2 there. **Do it once at most:** at 0 the Concord's ports shut.
- **The rest of the time** it is a dice player or a salvage pilot. Neither changes your reputation, and you can leave them.
- **Relighting Cinder (`A-11`)** costs you 1 Drift. If that takes you below 3, raiders stop you again until you have bought another round.

### Which Pays Better?
Neither. A program flew both captains for 200 days in 200 different galaxies:

| The middle voyage | Gunship | Diplomat |
| --- | --- | --- |
| Money, with the price of the upgrades | 14,486 CR | 14,427 CR |
| Money alone | 10,783 CR | 13,319 CR |
| Experience | 193 XP | 168 XP |
| Times stopped by raiders | 7 | 1 |

They earn the same. The Gunship has put about `2,700 CR` of it into guns and shields, and has more rank from the fights. The Diplomat has the money to spend on something else, and was a friend of the Drift by day 20 in half of the galaxies.

---

## 4. Worked Voyage: The Gunship (200 Days)

This voyage was flown by a program that keeps to the game's rules (`model/sim.py`), on seed **`$ACE1`**, the one the cartridge starts with. It leaves the story alone, trades, and fights:

- **Outcome:** Still flying on **Day 201**
- **Final State:** **6,752 CR** in cash, Rank **Commander (`216 XP`)**, **106 / 252** quadrants charted, **66 trades**, **7 raids**, **every single ship upgrade maxed (`T1 H1 S3 G3 D2 C1`)**!

### How the First 10 Days Tripled Starting Capital
| Day | Sector & Port | Action | Credits |
| --- | --- | --- | --- |
| **Day 1** | `H-9` Tollgate | **BUY 9 Medicine** (all cash into high-margin tech goods) | `400 -> 76 CR` |
| **Day 6** | `J-13` Dramar | **SELL 9 Medicine** (+846 CR profit!) → **BUY 18 Grain** | `460 -> 1,306 -> 966 CR` |
| **Day 8** | `I-14` Lacaskor | **SELL 18 Grain** → **BUY 20 Parts** (full hold!) | `1,038 -> 1,348 -> 200 CR` |
| **Day 10** | `J-14` Ixix | **SELL 20 Parts** (+1,240 CR!) → **BUY 20 Ore** | `200 -> 1,440 -> 914 CR` |

In **ten days**, four stops south of Tollgate turned 400 CR into **1,440 CR + a full hold of Ore**.

### The Mid-Game Refit & Raider Flip
- **Day 23:** Promoted to **Hauler (`20 XP`, `1,030 CR`)** while offloading Ore at `D-15 Drasta` (`1,650 CR`).
- **Day 27:** Encountered a raider at `F-14` while still unarmed — **paid** to protect the hold (`1,369 CR`).
- **Day 59 (`F-11` Milo — Tech 5+ Yard):** Arrived as a **Pilot (`51 XP`)** with **4,928 CR** and fitted **Hold 1, Tank 1, Shield 3, and Gun 3** in a single dock (spending `3,040 CR`, leaving `1,868 CR` working capital).
- **Days 64–192:** With `S3 G3` online, the captain switched from paying to **fighting every raider** (`E-16`, `K-2`, `J-8`, `N-7`, `C-6`, `A-2`) — collecting bounties and XP while cash climbed past **9,200 CR** (`Commander`, `178 XP`).
- **Day 198 (`B-3` Low Harbour):** Docked at the Drift's own drydock and bought **Drive 1 (`900 CR`)**, **Drive 2 (`1,800 CR`)**, and **Scanner (`400 CR`)** in one stop — leaving **7,038 CR** in the bank with a fully maxed-out ship!

**Lesson:** Don't trickle upgrades one at a time while flying half-empty. Put every spare credit into **Medicine** and **Parts** for the first two weeks until your hold is full every jump, then buy **Hold 1 + Tank 1**, and decide about raiders: guns, or friends.

---

## 5. Worked Voyage: The Drift Diplomat (200 Days)

The same galaxy and the same 200 days, with no gun and no shield. The program flew it first (`model/diplomat.py`), and then every step was pressed on the stick of the cartridge itself, with the same result.

- **Outcome:** Still flying on **Day 201**
- **Final state:** **9,192 CR** in cash, Rank **Captain (`165 XP`)**, **106 / 252** quadrants charted, **66 trades**, **35 jobs**, **not stopped once**, hull **20/20** and never repaired, upgrades `T1 H1 S0 G0 D2 C1`

### Friends in Ten Days, for 50 CR
You can fly this yourself. With seed `$ACE1`, the same people are in the bars if you do the same things in the same order.

| Day | Port | In the bar | Trade | Credits |
| --- | --- | --- | --- | --- |
| **1** | `H-9` Tollgate | A dice player: leave the dice | Take the **job** to `J-13`, buy **9 Medicine** | `400 -> 76` |
| **6** | `J-13` Dramar | A salvage pilot: leave it | The job pays **384**. Sell the Medicine, refuel, take the **job** to `I-14`, buy **18 Grain** | `76 -> 966` |
| **8** | `I-14` Lacaskor | A standoff: **buy the round** (Drift 2) | The job pays **72**. Sell the Grain, refuel, buy **20 Parts** | `966 -> 175` |
| **10** | `J-14` Ixix | A standoff: **buy the round** (Drift 3) | Sell the Parts, refuel, take the **job**, buy **20 Ore** | `175 -> 864` |

### What It Was Worth
- **The same road.** The two captains flew the same route for 200 days. Raiders were waiting at ten of the places they came to, three times at strength 3. They stopped the Gunship seven times. They let the Diplomat by every time.
- **Day 59 (`F-11` Milo):** Both captains put in at the same yard. The Gunship spent `3,040 CR` there. The Diplomat bought **Hold 1** and **Tank 1** for `600 CR`, and left with `4,678 CR` to trade with.
- **Day 151 and Day 188:** Two full holds made most of the late money: **30 Medicine** sold for `3,426 CR`, and **30 Luxuries** for `3,238 CR`.
- **Day 198 (`B-3` Low Harbour):** Both drives and the scanner for `3,100 CR`, with `9,478 CR` left.
- **At the end:** The Gunship had `6,752 CR` and the Diplomat `9,192 CR`. Count what the upgrades cost and the Gunship is ahead, `13,152 CR` to `12,892 CR`.

**Lesson:** Talk in every bar until you have 3 with the Drift. It costs less than paying off one raider of strength 2, and you can still buy guns later if you want the fights.

---

## 6. Beacons

- **Lantern Reach (`L-6`):** relit, the quadrants within 2 of it report **`1 DAY AHEAD`**, which is tomorrow's exact prices. Do it early if you trade in the east. The Concord minds: `-1` Concord reputation.
- **Cinder (`A-11`):** relit, it charts up to 25 western quadrants at once and makes the western news much fresher. Do it if you work the west, between Low Harbour (`B-3`) and Saltmarch (`D-13`). The Drift minds: `-1` Drift reputation.
- Each takes **2 Parts** and an Orbit `SCAN`.

---

## PART TWO: SPOILERS FROM HERE

**Stop here if you want to find the story yourself.** What follows names the places on the cartographer's trail, says what each one needs, and tells one voyage along it almost to the end. For a push in the right direction without the answers, use the first pages of [ORRY's Sealed Hint Book](HINT-BOOK.md) instead.

---

## 7. Wild Sites Worth a Detour

An Orbit `SCAN` costs no days, and each of these gives something once:

- **The Chandlery (`C-8`)** gives **+2 Parts**, which is what a dark beacon needs.
- **Coldwell (`G-14`)** gives **+60 CR**, just south of Concord space.
- **Drover's Cross (`H-1`)** gives **+1 Drift reputation**.
- **Pilgrim's Rest (`O-8`)** and **Quiet (`O-3`)** give **+15 XP** each, which helps toward **Captain (`100 XP`)** and the free answer at Meridian.
- **Tinder (`P-15`, +4 Fuel)** and **The Lee (`P-5`, +5 Hull)** help if you are in trouble on the eastern rim.

---

## 8. Building for the Story (About 3,400 CR in All)
You do **not** need a maxed-out ship to reach the Blind Spot. Only two upgrades are hard-gated by the story:
1. **150 CR** — Buy the torn log at Kestrel Station (`E-10`).
2. **Shield 1 (`250 CR`)** — Required for Marrow (`E-2`). Buy at Halcyon Yard (`F-6`) or any tech-5+ Yard.
3. **2 Parts (~100 CR)** — Required to relight Lantern Reach (`L-6`). (Or scavenge **+2 Parts free** from The Chandlery `C-8` via Orbit `SCAN`!)
4. **Waypoint 5 Fork:**
   - **Concord Route (Free):** Reach **Captain (`100 XP`)** and talk to the Scholar at Meridian (`J-7`).
   - **Drift Route (`300 CR`, any rank):** Pay the Drift Reader at Saltmarch (`D-13`). Often saves 20–40 days if you have cash before 100 XP.
5. **Drive 1 (`900 CR`) + Drive 2 (`1,800 CR`)** — Required for Threshold (`L-3`). Buy at Halcyon Yard (`F-6`) or Low Harbour (`B-3`).
6. **Raider Strategy:** With only Shield 1 and Gun 0, **PAY** raiders (`40 × strength` CR) instead of risking hull damage in the northern Drift — paying four Strength-1 raids costs 160 CR total, far cheaper than fitting Guns 3.
7. **Or make friends first:** The trail crosses the northern Drift, and at Drift reputation 3 nobody stops you there. Buy rounds in the Drift bars you pass. You still need Shield 1 for Marrow.

---

## 9. Worked Voyage: The Cartographer's Trail (132 Days)

This log is an actual playthrough generated by Long Haul's reference simulator (`python3 -m model.sim`) on canonical survey seed **`$ACE1`**, following the story spine with minimal ship upgrades:

- **Outcome:** `FOUND` (Blind Spot reached) on **Day 132**
- **Final State:** **876 CR**, Rank **Commander (`229 XP`)**, **101 / 252** quadrants charted, **5 / 6** beacons lit, **24 trades**, **4 raids** (all paid cleanly, **20/20 Hull** untouched), final upgrades **`Shield 1, Drive 2`**.

### Key Turning Points
| Day | Sector | Event & Tactical Takeaway |
| --- | --- | --- |
| **Day 5** | `E-10` Kestrel Station | Paid **150 CR** to the Dealer for the torn log (`CR 250`, `10 XP`, Rookie). Went straight for the trail while fuel was full. |
| **Day 12** | `I-4` Ninefold | Spoke to the dockhand witness (`+20 XP` -> **Hauler** rank at `31 XP`). Bought **4 Ore** locally (`CR 202 -> 70`) rather than flying out with an empty hold. |
| **Days 19–21** | `O-8` Dunorsta → `N-7` Marqu | Scooped **16 Grain** at Dunorsta (`CR 676 -> 332`), then dumped both **16 Grain** and **4 Ore** at Marqu (`CR 332 -> 868`), reloading **16 Parts** (`CR 480`). One clean two-stop Drift run funded the entire mid-game. |
| **Day 30** | `F-6` Halcyon Yard | Fitted **Shield 1** (`250 CR`, leaving `198 CR`) — unlocking Marrow. |
| **Day 34** | `E-2` Marrow | Scanned the First Follower's wreck (`+25 XP` -> **Pilot** at `64 XP`). |
| **Days 38–41** | `I-3` → `L-6` Lantern Reach | Paid a Strength-1 raider (`40 CR`) at `I-3` to keep Hull intact, then relit **Lantern Reach (`L-6`)** (`+25 XP` -> `90 XP`, 5/6 beacons lit, radius-2 charted, `1 DAY AHEAD` news active). |
| **Day 57** | `D-13` Saltmarch | **Smart shortcut:** Still 10 XP short of Captain rank for Meridian, the captain flew south-west to **Saltmarch** and paid the **Drift Reader (`300 CR`)** instead — decoding the log and hitting **Captain (`120 XP`)** from the reward itself (`CR 678`). |
| **Day 67** | `N-6` Last Light | Scanned the second follower's message (`150 XP`, `CR 624`). |
| **Day 88** | `F-6` Halcyon Yard | Installed **Drive 1 (`900 CR`)**, leaving `145 CR` to trade back up with 6-quadrant jumps. |
| **Days 92–98** | `F-2`, `E-1`, `H-3` | Paid three Strength-1 raids while trading across the northern rim (`CR 145 -> 1,673`, promoted to **Commander** at `170 XP`). |
| **Day 125** | `F-6` Halcyon Yard | Installed **Drive 2 (`1,800 CR`)**, finishing with `876 CR` spare. |
| **Days 131–132** | `L-3` Threshold → `M-4` Blind Spot | Unsealed `M-4` (`228 XP`) and jumped straight into the finale on Day 132. |

**Lesson:** Notice how little capital the story requires when you trade *along* your route instead of grinding separately: just **24 trades** funded Shield 1, the Saltmarch shortcut, and both Drive tiers in 132 days.
