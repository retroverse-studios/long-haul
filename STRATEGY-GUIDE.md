# LONG HAUL — Captain's Strategy Guide & Worked Voyages

*Trade Economics, News-Delay Betting, Ship Build Orders, Beacon ROI, and Two Real Simulated Voyages on Canonical Survey Seed `$ACE1`*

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

## 2. Ship Build Orders: Story Sprinter vs. Free Trader

Your upgrade order depends on whether you are racing the Cartographer's trail or building a deep-space fortune.

### Path A — The Story Sprinter (Minimal Budget: ~3,400 CR Total)
You do **not** need a maxed-out ship to reach the Blind Spot. Only two upgrades are hard-gated by the story:
1. **150 CR** — Buy the torn log at Kestrel Station (`E-10`).
2. **Shield 1 (`250 CR`)** — Required for Marrow (`E-2`). Buy at Halcyon Yard (`F-6`) or any tech-5+ Yard.
3. **2 Parts (~100 CR)** — Required to relight Lantern Reach (`L-6`). (Or scavenge **+2 Parts free** from The Chandlery `C-8` via Orbit `SCAN`!)
4. **Waypoint 5 Fork:**
   - **Concord Route (Free):** Reach **Captain (`100 XP`)** and talk to the Scholar at Meridian (`J-7`).
   - **Drift Route (`300 CR`, any rank):** Pay the Drift Reader at Saltmarch (`D-13`). Often saves 20–40 days if you have cash before 100 XP.
5. **Drive 1 (`900 CR`) + Drive 2 (`1,800 CR`)** — Required for Threshold (`L-3`). Buy at Halcyon Yard (`F-6`) or Low Harbour (`B-3`).
6. **Raider Strategy:** With only Shield 1 and Gun 0, **PAY** raiders (`40 × strength` CR) instead of risking hull damage in the northern Drift — paying four Strength-1 raids costs 160 CR total, far cheaper than fitting Guns 3.

### Path B — The Free Trader / Bounty Hunter (Snowball Build)
1. **Days 1–15:** Flip high-margin **Medicine** and **Parts** inside the Concord Core until you pass **1,500 CR**. Pair every leg with a Bar **Job** heading in the same quadrant direction.
2. **First Refits:** Buy **Hold 1 (`300 CR`)** and **Tank 1 (`300 CR`)** first. Expanding your hold from 20 to 30 units increases profit per trip by **+50%** immediately; expanding fuel from 20 to 30 lets you cross the Drift without detouring for fuel.
3. **Combat or Immunity (Pick One):**
   - **Gunship:** Fit **Shield 3 (`1,500 CR` total)** + **Gun 3 (`1,200 CR` total)**. Your combat odds jump near the 240/256 ceiling, turning every Drift raider into a free `30–90 CR` + `5–15 XP` payday.
   - **Drift Diplomat:** Push **Drift Rep to 3** (visit Drover's Cross `H-1` for `+1`, win/buy a round at Drift bars, or evade Concord checks). At Drift Rep 3, raiders **never attack you** — you can fly an unarmed cargo hauler across `D3` space in complete peace.
4. **Endgame Mobility:** Visit **Halcyon Yard (`F-6`)** or **Low Harbour (`B-3`)** for **Drive 2 (`2,700 CR`)** and **Scanner (`400 CR`)**.

---

## 3. Beacon Economics & Wild-Site Shortcuts

- **Relight Lantern Reach (`L-6`) early** if you plan to trade in the eastern sector: once lit, every quadrant within Chebyshev radius 2 of `L-6` reports **`1 DAY AHEAD`** (tomorrow's exact prices!). That eliminates news-delay guesswork across 21 quadrants.
- **Relight Cinder (`A-11`)** if you run western Drift loops between Low Harbour (`B-3`) and Saltmarch (`D-13`): it charts up to 25 western quadrants in one sweep and cuts western news delay dramatically (at the cost of `-1` Drift Rep).
- **Free early-game wild sites (Orbit `SCAN`, 0 days):**
  - **The Chandlery (`C-8`)** gives **+2 Parts** — literally the exact 2 Parts you need to relight Lantern Reach (`L-6`) for free!
  - **Coldwell (`G-14`)** gives **+60 CR** right south of the Concord Core.
  - **Pilgrim's Rest (`O-8`)** and **Quiet (`O-3`)** each award **+15 XP** — fast jumps toward **Captain (`100 XP`)** if you want Meridian's free Scholar decode.
  - **Tinder (`P-15`, +4 Fuel)** and **The Lee (`P-5`, +5 Hull)** act as free emergency pit stops on the eastern rim.

---

## 4. Worked Example 1 — The Cartographer's Trail (132-Day Simulated Run)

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

---

## 5. Worked Example 2 — The Free Trader Snowball (200-Day Simulated Run)

This second run from `model/sim.py` on seed **`$ACE1`** ignores the main story completely and plays pure open-world trading and combat:

- **Outcome:** Still flying on **Day 201**
- **Final State:** **6,752 CR** in cash, Rank **Commander (`216 XP`)**, **106 / 252** quadrants charted, **66 trades**, **7 raids**, **every single ship upgrade maxed (`T1 H1 S3 G3 D2 C1`)**!

### How the First 10 Days Tripled Starting Capital
| Day | Sector & Port | Action | Credits |
| --- | --- | --- | --- |
| **Day 1** | `H-9` Tollgate | **BUY 9 Medicine** (all cash into high-margin tech goods) | `400 -> 76 CR` |
| **Day 6** | `J-13` Dramar | **SELL 9 Medicine** (+846 CR profit!) → **BUY 18 Grain** | `460 -> 1,306 -> 966 CR` |
| **Day 8** | `I-14` Lacaskor | **SELL 18 Grain** → **BUY 20 Parts** (full hold!) | `1,038 -> 1,348 -> 200 CR` |
| **Day 10** | `J-14` Ixix | **SELL 20 Parts** (+1,240 CR!) → **BUY 20 Ore** | `200 -> 1,440 -> 914 CR` |

In **ten days**, four hops across the southern Concord turned 400 CR into **1,440 CR + a full hold of Ore**.

### The Mid-Game Refit & Raider Flip
- **Day 23:** Promoted to **Hauler (`20 XP`, `1,030 CR`)** while offloading Ore at `D-15 Drasta` (`1,650 CR`).
- **Day 27:** Encountered a raider at `F-14` while still unarmed — **paid** to protect the hold (`1,369 CR`).
- **Day 59 (`F-11` Milo — Tech 5+ Yard):** Arrived as a **Pilot (`51 XP`)** with **4,928 CR** and fitted **Hold 1, Tank 1, Shield 3, and Gun 3** in a single dock (spending `3,040 CR`, leaving `1,868 CR` working capital).
- **Days 64–192:** With `S3 G3` online, the captain switched from paying to **fighting every raider** (`E-16`, `K-2`, `J-8`, `N-7`, `C-6`, `A-2`) — collecting bounties and XP while cash climbed past **9,200 CR** (`Commander`, `178 XP`).
- **Day 198 (`B-3` Low Harbour):** Docked at the Drift's own drydock and bought **Drive 1 (`900 CR`)**, **Drive 2 (`1,800 CR`)**, and **Scanner (`400 CR`)** in one stop — leaving **7,038 CR** in the bank with a fully maxed-out ship!

**Lesson:** Don't trickle upgrades one at a time while flying half-empty. Put every spare credit into **Medicine** and **Parts** for the first two weeks until your hold is full every jump, then grab **Hold 1 + Tank 1** and either **S3/G3** or **Drift Rep 3** to own the Drift lanes.

---

*For controls and setup, see [`MANUAL.md`](MANUAL.md). For the spoiler-free sector reference, see [`COMPANION-BOOK.md`](COMPANION-BOOK.md). For progressive story hints, see [`HINT-BOOK.md`](HINT-BOOK.md).*
