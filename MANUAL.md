# LONG HAUL — Instruction Manual

**For the Atari 2600 Video Computer System (64K 3E Bankswitched Cartridge)**  
*Pure 6507 · NTSC 262 Scanlines · 1 Player · Joystick Controller · SaveKey / AtariVox*

> *Out beyond the Concord's relay beacons, nothing moves faster than a ship — and that includes news. A grain shortage ten quadrants away was ten days old before you ever heard of it. Plot a course, watch the stars stream past, drop into orbit, trade on old rumours, and follow a cartographer's ghost toward the one sector on every chart that cannot be filled.*

---

## 1. Setting Up Your Cartridge

### On Real Hardware (Atari 2600 / 7800 with Harmony, UnoCart, PlusCart, or 3E Cartridge)
1. Plug one Atari Joystick into the **Left Controller Port**.
2. *(Optional)* Plug a **SaveKey** or **AtariVox** into the **Right Controller Port** to save and resume your voyage.
3. Load `longhaul.bin` with **3E bankswitching** enabled.
4. Set the **Left Difficulty Switch**:
   - **B (Default):** **Scanlines mode** for 96×80 text and illustrated screens (steady, zero flicker on any CRT or modern LCD).
   - **A:** **30 Hz Flicker mode** for 96×80 screens (taller perceived lines on a CRT television).
   - You can also switch between Scanlines and Flicker live from the in-game **Options** screen — no console switch needed.

### In Your Browser
Play the exact 64K 3E cartridge in your browser at [long-haul.retroverse.studio](https://long-haul.retroverse.studio/). Click the screen to focus, then use the Arrow keys, Space (Fire), and the `SELECT` / `RESET` buttons below the monitor.

### In Stella (Emulator)
```bash
stella -type 3E -rc savekey build/longhaul.bin
```
Pass `-type 3E` so Stella enables the cartridge's 3E RAM banks, and `-rc savekey` to plug an emulated SaveKey into Port 2.

### Console Switches
| Switch | Function |
| --- | --- |
| **Game Reset** | Return to the Title Screen from any room (keeps your voyage ready to `RESUME`); on the Title Screen, sets out (or resumes) at once |
| **Game Select** | Cycle the four **Chart Overlays** (`CHART` → `DANGER` → `NEWS` → `MARKET`); from the **Bridge** or a **Port**, jump straight back to the Chart. From the Bridge, choosing `BACK` and then `> CHART` does the same |
| **Left Difficulty** | Live toggle between **Scanlines (B)** and **30 Hz Flicker (A)** on every screen |

---

## 2. Title Screen & In-Game Options

Power-on boots to the illustrated **Title Screen** showing your freighter crossing a planetary horizon beneath a twinkling relay beacon, with a live status strip (`$ACE1  SCAN  SFX ON`) and menu below:

- **Up / Down:** Highlight **`SET OUT`** (or **`RESUME`** and **`NEW GAME`** when a voyage is under way), **`LOAD GAME`**, **`OPTIONS`**, or **`HOW TO PLAY`**. When a voyage has ended, **`VOYAGE REPORT`** is the first line.
- **Fire:** Confirm the highlighted item.

### How to Play
**`HOW TO PLAY`** has the rules on one page. Press **Down** there for a square code: point a phone's camera at it and this manual opens. **Fire** goes back.

### Options & Seed Screen
Every hardware switch and voyage setting is also configurable in-game from **`OPTIONS`**:

| Option | Controls & What It Does |
| --- | --- |
| **`SEED HEX  $xxxx`** | **Left / Right** moves the caret (`^`) under one of the four hex digits; **Fire** increments that digit. Every non-zero 16-bit seed (`$0001`–`$FFFF`) generates a different sea of procedural stars, worlds, and markets while keeping the 24 written worlds, 6 relay beacons, and the Blind Spot in their fixed places. |
| **`ROLL RANDOM SEED`** | **Fire** rolls a fresh non-zero galaxy seed. |
| **`ALMANAC SEED $ACE1`** | **Fire** restores the canonical survey seed **`$ACE1`**, which matches *The Concord Shipping Almanac* (`COMPANION-BOOK.md`) and the worked voyages in `STRATEGY-GUIDE.md`. |
| **`DISPLAY   SCANLINES / FLICKER`** | **Left / Right** or **Fire** toggles Scanlines and 30 Hz Flicker live (stays in sync with the Left Difficulty Switch). |
| **`SOUND     ON / OFF`** | **Left / Right** or **Fire** mutes or unmutes all TIA sound effects, warp hum, and Title music. Your choice persists across new games. |
| **`BACK TO TITLE`** | **Fire** or **Left** returns to the Title Screen. |

---

## 3. Your First Ten Days Out of Tollgate

1. From the Title Screen, press **Fire** on **`> SET OUT`**. The words **`CHARTING THE GALAXY`** stay for about three seconds while the cartridge works out all 256 quadrants, and then the chart comes up by itself. Your freighter starts at **Tollgate (`H-9`)** on Day 1 with **400 CR**, **20/20 Fuel**, **20/20 Hull**, an empty **20-unit Hold**, a **Range-4 Drive**, and your ship's robot **ORRY**.
2. On the **Galaxy Chart**, your white marker sits on `H-9`. Press **Fire** while the gold cursor is on your own quadrant to look at `H-9`.
3. On the **Quadrant Screen**, `> TOLLGATE CAP 7 D0` is selected. Press **Fire** to drop into **Orbit**, then press **Fire** on **`> DOCK`**. (You start docked at Tollgate, so your first dock costs 0 days.)
4. You arrive on the **Concourse**. Press **Fire** on **`> EXCHANGE`** to check local prices. Capitals like Tollgate sell **Medicine** and **Luxuries** cheaply; buy a few units of **Medicine** (press Fire, adjust count with Up/Down, press Fire to buy). With an empty hold the Exchange opens on something to buy; with goods aboard that sell here, it opens on those.
5. Press **Left** to highlight **`> BACK`**, return to the Concourse, and visit **`> BAR`** to check the **Jobs Board** (`> JOB TO ...`) — taking a passenger or parcel heading toward a nearby Concord world pays pure profit on delivery.
6. Press **Select** to undock straight back to the **Galaxy Chart**. Press **Select** repeatedly to cycle the overlays:
   - **`CHART`** (blue = charted, light blue = in jump range, white dots = ports, pulsing dots = jobs / discovered sites)
   - **`DANGER`** (green = calm, red = wild / raider risk)
   - **`NEWS`** (white = news <= 2 days old, grey = stale news; beacons pulse here)
   - **`MARKET`** (yellow = a buyer pays well for cargo in your hold, as heard through the news)
7. Move the cursor to a nearby yellow buyer within 4 quadrants (for example, `E-10 KESTREL STATION` is 3 quadrants west-southwest — where ORRY's first lead also waits in the Bar!) and press **Fire** to jump.
8. Watch your star shrink behind you and the stars stream past (or press **Fire** to skip straight to arrival), drop into **Orbit**, **`DOCK`**, sell your cargo at the **Exchange**, refuel at **Services**, and visit the **Bar** (`TALK` and `RUMOUR`).
9. Whenever you want to check your ship, upgrades, cargo, active jobs, or ORRY's current lead without docking, scroll right past `> CHART` on any Quadrant screen to **`> BRIDGE`**.

---

## 4. Screens & Controls

### Galaxy Chart (`ROOM_CHART`)
- **Joystick:** Move the gold cursor across the 16×16 grid (`A-1` to `P-16`).
- **Select:** Cycle the four overlays (`CHART` → `DANGER` → `NEWS` → `MARKET`).
- **Fire on your own quadrant:** Enter the **Quadrant Screen** (0 days, 0 fuel).
- **Fire on another quadrant:** Jump there if within your drive's range (`4`, `6`, or `8` quadrants) and fuel (`1 fuel` and `1 day` per quadrant, Chebyshev diagonal distance). Charting a new quadrant awards **+1 XP**.
- **Pulsing Dots & Cursor Tags:**
  - `JOB` — active delivery destination (pulses on all overlays).
  - `SITE` — wild/story site pinned by a Bar rumour or clue (pulses on `CHART`).
  - `BCN` — relay beacon (fast pulse when lit, slow pulse when dark & charted on `NEWS`).
  - `M-4..N-5` shimmers with static and reads **`SEALED`** until you unlock the edge.

### Quadrant Screen (`ROOM_QUAD`)
- On a jump the star you leave shrinks behind you, and the stars stream past to the hum of the warp engine; press **Fire** to skip straight to arrival. The jump into the Blind Spot is a tunnel of grey rings.
- **Left / Right:** Step through the quadrant's worlds (up to 3), **`> CHART`**, and **`> BRIDGE`**.
- **Fire:** Enter **Orbit** around the selected world, return to the **Chart**, or open the **Bridge**.
- Line 2 suffixes, after a world: `D0`–`D3` (danger level; beside `> CHART` it is spelled out, as `DANGER 1`), `S` (station present), `N` (nebula present). Long lines page automatically every ~2 seconds like a roadside sign.

### Orbit Screen (`ROOM_ORBIT`)
- Shows the world banded in its kind's colour, animated by type: drifting cloud bands (Farms), pulsing city or beacon light (Capitals, Yards, Lantern Reach), orbiting moon with behind-disc occlusion (Free Ports, Outposts), or still (Mines, barren rocks).
- **Left / Right:** Step between **`DOCK`** (market worlds only), **`LEAVE`**, and **`SCAN`**.
- **Fire on `DOCK`:** Land at the Port Hub. Costs **1 day** (0 days if already docked here) and automatically pays out any held jobs addressed to this world.
- **Fire on `SCAN`:** Costs **0 days and 0 fuel**!
  - On a **market world**: if you own a **Scanner**, displays all live prices (`G O P M L`) from orbit before you spend a day docking.
  - On a **wild or edge world**: triggers ORRY telemetry, collects one-time salvage/discovery rewards at the 11 wild sites, relights dark beacons (`CINDER A-11`, `LANTERN REACH L-6`) when carrying **2 Parts**, or advances story waypoints.

### Four-Place Port Hub (`ROOM_PORT`)
Every market port opens on its illustrated **Concourse** (`96×64` scene with a blinking relay beacon when the port sits inside a lit beacon's network):

| Place | What You Can Do |
| --- | --- |
| **`EXCHANGE`** | Buy and sell the five goods (**Grain**, **Ore**, **Parts**, **Medicine**, **Luxuries**). Press **Fire** to open an amount (starts at the maximum affordable/held), **Up / Down** to adjust, **Fire** to trade, **Left** to back out. Your own trades move local prices for 8 days. |
| **`SERVICES` / `YARD`** | Buy **Fuel** (cheaper at higher-tech worlds and Brightwater) and **Hull Repairs** (`8 CR` per point). Yards of tech 5+ sell **Tank** (`+10 fuel`, 300 CR), **Hold** (`+10 cargo`, 300 CR), **Shields** (250 / 500 / 750 CR), and **Guns** (200 / 400 / 600 CR). **Halcyon Yard (`F-6`)** and **Low Harbour (`B-3`)** also sell **Drive** upgrades (900 / 1,800 CR) and the **Scanner** (400 CR). |
| **`BAR`** | Check the **Jobs Board** (`JOB` — up to 3 active jobs held), buy a **Rumour** (`30 CR` — pins an undiscovered wild site onto your Chart), or **`TALK`** to meet story contacts and dynamic port patrons (1 dynamic encounter per port per day: Drift standoffs, Concord marshal checks, spacer's dice wagers, salvage pilots). |
| **`LAUNCH`** | Undock back to the Quadrant Screen. Or press **Select** anywhere in Port to undock straight to the Galaxy Chart. |

### The Bridge & Saving (`ROOM_BRIDGE`)
Reachable from any Quadrant screen (`> BRIDGE`) at zero cost. Displays Day, Seed, Credits, Concord Rank, Fuel, Hull, Hold, Jump Range, all 6 Upgrade tiers (`T H S G D C`), Concord & Drift Reputation, Cargo, Active Jobs, and **ORRY's current 1-line lead**.

Row 9 controls:
- **Left / Right:** Step between **`BACK`**, **`SAVE`** and **`REPORT`**.
- **Fire on `BACK`:** Return to the Quadrant Screen.
- **Select:** Jump straight to the Galaxy Chart.
- **Fire on `SAVE`:** Writes your complete voyage (seed, ship, credits, cargo, upgrades, XP, reputation, flags, active jobs, charted map, lit beacons, discovered & visited sites) to a Port 2 **SaveKey / AtariVox** at EEPROM `$3100..$317F` (separate from *Last Spur*'s `$3000..$309F` slot so both games share one SaveKey safely). Load it anytime from **`LOAD GAME`** on the Title Screen.
- **Fire on `REPORT`:** Draws the voyage so far as a square code (see the next section). **Fire** goes back to the Bridge, and the voyage goes on.

---

## 5. The Voyage Report

The ship keeps a ledger: every quadrant you stop at, what you made there, and what went on fuel, repairs, upgrades and everything else. The report shows it on a phone, a tablet or a computer.

1. Choose **`REPORT`** on the Bridge. When a voyage ends, whichever way it ends, the code comes up by itself.
2. Give the cartridge three or four seconds to draw it, and point your phone's camera at the screen. The page that opens is at `reports.retroverse.studio`.
3. **Fire** goes back. After an ending you are on the Title Screen, where **`VOYAGE REPORT`** draws the code again until you set out, load a game or switch off.

On the page you can fly the route again stop by stop, see where the profit came from, give the voyage a name, print it, and keep it in your own browser with your other voyages. Nothing is sent to a server: the whole report is in the code. Scan the same voyage again later and it takes the place of the earlier one.

- **Long voyages:** a code holds about forty stops. If you made more, the quadrants you only passed through are left out first, and then the stops where you made least. The books are always of the whole voyage.
- **Loaded voyages:** a SaveKey holds the ship and not its ledger, so the report of a loaded voyage starts from the day you saved.

---

## 6. Hazards, Beacons, and Survival

- **News at Ship Speed:** News from a quadrant is as old as its distance from you — or shorter if routed through **lit relay beacons** (4 Concord beacons are lit at start; `L-6 LANTERN REACH` and `A-11 CINDER` start dark and can be relit with **2 Parts** via Orbit `SCAN`, charting everything within radius 2).
- **Raiders:** Jumping into quadrants with Danger 1–3 risks a Raider ambush card (`PAY` 40 × strength CR, or `FIGHT` using Guns, Shields, and Rank). Earning **Drift Reputation 3** grants safe passage from raiders!
- **Hull 0 (`SHIP DESTROYED`):** Losing your last hull point in a firefight ends the voyage: its report comes up, and then the Title Screen.
- **Emergency Tow & Stranded:** If you hit **0 Fuel** in a quadrant with a port, dock locally to refuel. If you hit **0 Fuel** in a portless quadrant with **50+ CR**, a **Concord Emergency Tow** hauls you back to Tollgate (`-50 CR`, `+5 days`, `6 Fuel`). With under 50 CR, your ship drifts dark (`STRANDED`), and the voyage ends.

---

## 7. About This Cartridge

*Long Haul* was created by **Michael Borck** (RetroVerse Studios) with the help of generative AI models, working under his direction. Every build is verified frame by frame against the Python reference model in a cycle-exact 6507 emulator (all frames locked to 262 NTSC scanlines, zero out-of-bounds reads or writes). For the full breakdown of who did what and how it is checked, see [`AI-USE.md`](AI-USE.md). For the story behind the build, see [`MAKING-OF.md`](MAKING-OF.md).

---

*Licensed under CC BY-NC-SA 4.0.*
