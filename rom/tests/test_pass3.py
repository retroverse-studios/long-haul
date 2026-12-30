"""Pass 3: Title & Options/Seed, live Scanlines/Flicker switch, Bridge screen,
and Chart signposting (active jobs, beacons, discovered sites).

    python3 tests/test_pass3.py          (make test)
"""
from rig import GAL, ROOM_BRIDGE, ROOM_CHART, ROOM_ORBIT, ROOM_QUAD, ROOM_TITLE, SEED, Rom, as_seen, report
from test_picture import PIX, dots_of


def dot_lit(lab, x, y):
    """True if quadrant (x, y)'s playfield dot is currently lit in CkDots."""
    bank = lab.m.e3ram[1 if y < 8 else 2]
    at = lab.sym["CkDots"] - 0xF000 + 8 * (y & 7) + 2
    return PIX[x] in dots_of(bank[at:at + 5])


def frame_sw(lab, left_a=False, **inputs):
    """Run one frame with explicit left difficulty switch (SWCHB bit 6)."""
    lines = lab.run.frame(left_a=left_a, **inputs)
    if lines != 262:
        lab.bad_frames.append((lab.n, lines))
    lab.n += 1


def seed_of(lab):
    return lab.z("seed") | (lab.z("seed", 1) << 8)


def put_job(lab, slot, x, y, due, units=2, idx=0, flags=0x80):
    """Write a held job directly into RAM bank 3 JOBS[slot]."""
    st = lab.m.e3ram[lab.sym["STATE"]]
    at = lab.sym["JOBS"] + slot * 10
    wid = ((y * 16 + x) << 2) | idx
    st[at + 0] = flags
    st[at + 1] = units
    st[at + 2] = 100
    st[at + 3] = 0
    st[at + 4] = due & 0xFF
    st[at + 5] = (due >> 8) & 0xFF
    st[at + 6] = 0
    st[at + 7] = 0
    st[at + 8] = wid & 0xFF
    st[at + 9] = (wid >> 8) & 0xFF


def clear_jobs(lab):
    st = lab.m.e3ram[lab.sym["STATE"]]
    at = lab.sym["JOBS"]
    for i in range(30):
        st[at + i] = 0


def test_title_and_options(r):
    lab = Rom()
    lab.until(lab.title_ready, 200, "power-on title")
    r.append((lab.z("room") == ROOM_TITLE and seed_of(lab) == SEED and lab.z("flicker") == 0,
              f"power-on opens Title: room {lab.z('room')}, seed ${seed_of(lab):04X}, flicker {lab.z('flicker')}"))

    # Check initial Illustrated Title rows (TiRowYT = 42, 50, 58, 66, 74)
    rows = [lab.text(y) for y in (42, 50, 58, 66, 74)]
    want = [
        as_seen("$ACE1  SCAN  SFX ON".ljust(24)),
        as_seen("> SET OUT".ljust(24)),
        as_seen("  LOAD GAME".ljust(24)),
        as_seen("  OPTIONS".ljust(24)),
        as_seen("  HOW TO PLAY".ljust(24)),
    ]
    r.append((rows == want, "Illustrated Title rows match initial state" + ("" if rows == want else f": got {rows!r}")))

    # Enter OPTIONS (Down x2 + Fire)
    lab.press("D")
    lab.press("D")
    lab.press(fire=True)
    lab.until(lab.title_ready, 160, "options screen")
    r.append((lab.z("tmode") == 1 and lab.text(4) == as_seen("    OPTIONS AND SEED".ljust(24)),
              f"OPTIONS opens cleanly: \"{lab.text(4).strip()}\""))

    # Edit hex seed: nibble 0 ($ACE1 -> $BCE1), Right -> nibble 1 ($BCE1 -> $BDE1)
    lab.press(fire=True)
    lab.until(lab.title_ready, 120, "seed nibble 0")
    s1 = seed_of(lab)
    lab.press("R")
    lab.press(fire=True)
    lab.until(lab.title_ready, 120, "seed nibble 1")
    s2 = seed_of(lab)
    caret = lab.text(24)
    r.append((s1 == 0xBCE1 and s2 == 0xBDE1 and caret[14] == "^",
              f"seed hex editor: ${s1:04X} -> ${s2:04X}, caret col {caret.find('^')}"))

    # Roll random seed (Down + Fire)
    lab.press("D")
    lab.press(fire=True)
    lab.until(lab.title_ready, 120, "roll random seed")
    s3 = seed_of(lab)
    r.append((s3 != 0 and s3 != s2, f"ROLL RANDOM SEED gives non-zero ${s3:04X}"))

    # Almanac $ACE1 (Down + Fire)
    lab.press("D")
    lab.press(fire=True)
    lab.until(lab.title_ready, 120, "almanac seed")
    r.append((seed_of(lab) == SEED, f"ALMANAC SEED restores ${seed_of(lab):04X}"))

    # Display toggle via menu (Down + Fire -> FLICKER)
    lab.press("D")
    lab.press(fire=True)
    lab.until(lab.title_ready, 120, "flicker toggle")
    r.append((lab.z("flicker") == 1 and lab.text(54) == as_seen("> DISPLAY   FLICKER".ljust(24)),
              f"menu toggles FLICKER: \"{lab.text(54).strip()}\""))

    # Live left difficulty switch toggle (SWCHB bit 6: false -> true flips flicker back to 0)
    for _ in range(50):
        frame_sw(lab, left_a=True)
        if lab.title_ready() and lab.z("flicker") == 0:
            break
    f_after_a = lab.z("flicker")
    txt_a = lab.text(54)
    for _ in range(50):
        frame_sw(lab, left_a=False)
        if lab.title_ready() and lab.z("flicker") == 1:
            break
    f_after_b = lab.z("flicker")
    # Toggle back to scanlines via menu
    lab.press(fire=True)
    lab.until(lab.title_ready, 120, "back to scanlines")
    r.append((f_after_a == 0 and f_after_b == 1 and lab.z("flicker") == 0
              and txt_a == as_seen("> DISPLAY   SCANLINES".ljust(24)),
              f"left difficulty switch toggles SCANLINES/FLICKER live ({f_after_a}->{f_after_b}->{lab.z('flicker')})"))

    # Sound ON/OFF toggle (Down -> SOUND, Fire -> OFF, Fire -> ON)
    lab.press("D")
    lab.press(fire=True)
    lab.until(lab.title_ready, 120, "sound off")
    snd_off = lab.text(64)
    lab.press(fire=True)
    lab.until(lab.title_ready, 120, "sound on")
    snd_on = lab.text(64)
    r.append((snd_off == as_seen("> SOUND     OFF".ljust(24))
              and snd_on == as_seen("> SOUND     ON".ljust(24)),
              f"OPTIONS toggles SOUND live: \"{snd_off.strip()}\" -> \"{snd_on.strip()}\""))

    # Back to Title (Down + Fire) -> SET OUT (Fire)
    lab.press("D")
    lab.press(fire=True)
    lab.until(lab.title_ready, 160, "back to title")
    lab.press(fire=True)
    lab.until(lab.chart_ready, 900, "chart after SET OUT")
    r.append((lab.z("room") == ROOM_CHART and lab.z("hasgame") == 1, "SET OUT deals game and sets hasgame=1"))

    # Jump to I-9, return to Chart (day=2, fuel=19, shipx=8)
    lab.press("R")
    lab.press(fire=True)
    lab.until(lab.quad_ready, 400, "I-9 after jump")
    lab.back()
    r.append((lab.z("shipx") == 8 and lab.z("day") == 2 and lab.z("fuel") == 19,
              f"jumped to I-9: day {lab.z('day')}, fuel {lab.z('fuel')}"))

    # RESET from Chart -> Title shows RESUME / NEW GAME / LOAD GAME / OPTIONS / HOW TO PLAY
    lab.press(reset=True)
    lab.until(lab.title_ready, 200, "title after RESET")
    t_res = [lab.text(y) for y in (42, 50, 58, 66, 74)]
    w_res = [as_seen("> RESUME".ljust(24)), as_seen("  NEW GAME".ljust(24)),
             as_seen("  LOAD GAME".ljust(24)), as_seen("  OPTIONS".ljust(24)), as_seen("  HOW TO PLAY".ljust(24))]
    r.append((t_res == w_res, "RESET in play opens Title with RESUME / NEW GAME / LOAD GAME / OPTIONS / HOW TO PLAY"))

    # RESUME preserves ship position, day, fuel
    lab.press(fire=True)
    lab.until(lab.chart_ready, 900, "chart after RESUME")
    r.append((lab.z("shipx") == 8 and lab.z("day") == 2 and lab.z("fuel") == 19,
              f"RESUME preserves game state: shipx {lab.z('shipx')}, day {lab.z('day')}, fuel {lab.z('fuel')}"))

    # RESET -> NEW GAME resets to H-9, day 1, fuel 20
    lab.press(reset=True)
    lab.until(lab.title_ready, 200, "title before NEW GAME")
    lab.press("D")
    lab.press(fire=True)
    lab.until(lab.chart_ready, 900, "chart after NEW GAME")
    r.append((lab.z("shipx") == 7 and lab.z("day") == 1 and lab.z("fuel") == 20,
              f"NEW GAME resets to H-9, day {lab.z('day')}, fuel {lab.z('fuel')}"))

    # Verify RESET from Quadrant and Orbit also returns to Title
    lab.look(7, 8)
    lab.press(reset=True)
    lab.until(lab.title_ready, 200, "title from Quadrant RESET")
    ok_q = lab.z("room") == ROOM_TITLE
    lab.press(fire=True)
    lab.until(lab.chart_ready, 900, "resume after Quadrant RESET")
    lab.look(7, 8)
    lab.press(fire=True)  # enter Orbit at Tollgate
    lab.until(lambda: lab.z("room") == ROOM_ORBIT and lab.z("clearing") == 0, 200, "orbit")
    # Run a few frames in Flicker mode too inside Orbit to verify OrbitKern scanlines/flicker
    lab.poke("flicker", 1)
    lab.frames(10)
    lab.poke("flicker", 0)
    lab.frames(10)
    lab.press(reset=True)
    lab.until(lab.title_ready, 200, "title from Orbit RESET")
    r.append((ok_q and lab.z("room") == ROOM_TITLE, "RESET from Quadrant and Orbit returns to Title"))
    lab.finish(r)


def test_bridge(r):
    lab = Rom()
    lab.boot()
    lab.look(7, 8)  # H-9 TOLLGATE

    # Navigate right past CHART to > BRIDGE
    while lab.z("qsel") <= lab.z("qr_n"):
        lab.press("R")
    lab.until(lab.quad_ready, 120, "BRIDGE selection in Quadrant")
    l2 = lab.text(lab.sym["KN_ROW"])
    r.append((l2 == as_seen("> BRIDGE".ljust(24)), f"Quadrant menu offers Bridge without docking: \"{l2.strip()}\""))

    # Open Bridge
    lab.press(fire=True)
    lab.until(lab.bridge_ready, 200, "initial Bridge")
    got0 = [lab.text(y) for y in range(0, 80, 8)]
    want0 = [
        as_seen("BRIDGE D1 $ACE1".ljust(24)),
        as_seen("CR 400 ROOKIE".ljust(24)),
        as_seen("FUEL 20/20 HULL 20/20".ljust(24)),
        as_seen("HOLD 0/20 RNG 4".ljust(24)),
        as_seen("UP T0 H0 S0 G0 D0 C0".ljust(24)),
        as_seen("REP CONCORD 2 DRIFT 1".ljust(24)),
        as_seen("CARGO G0 O0 P0 M0 L0".ljust(24)),
        as_seen("JOBS NONE".ljust(24)),
        as_seen("ORRY: KESTREL E-10 LOG".ljust(24)),
        as_seen("> BACK    SAVE    REPORT".ljust(24)),
    ]
    r.append((got0 == want0, "Bridge initial 10 rows match ship state"
              + ("" if got0 == want0 else f": diff {[(i, g.strip(), w.strip()) for i, (g, w) in enumerate(zip(got0, want0)) if g != w]}")))

    # Return to Quadrant via Fire (verify arrive=1 skips jump and reloads H-9)
    lab.press(fire=True)
    lab.until(lab.quad_ready, 200, "return from Bridge to Quadrant")
    r.append((lab.z("room") == ROOM_QUAD and lab.z("shipx") == 7 and lab.z("shipy") == 8,
              "Fire on Bridge returns to Quadrant without jumping"))

    # Upgrade ship state, add 3 active jobs, advance ORRY flags, and re-open Bridge
    st = lab.m.e3ram[lab.sym["STATE"]]
    sh = lab.sym["SHIP"]
    lab.poke("day", 142)
    lab.poke("day", 0, 1)
    lab.poke("fuel", 27)
    st[sh + lab.sym["SH_CREDIT"]] = 12345 & 0xFF
    st[sh + lab.sym["SH_CREDIT"] + 1] = 12345 >> 8
    st[sh + lab.sym["SH_XP"]] = 260 & 0xFF
    st[sh + lab.sym["SH_XP"] + 1] = 260 >> 8
    st[sh + lab.sym["SH_HULL"]] = 17
    st[sh + lab.sym["SH_TANK"]] = 1
    st[sh + lab.sym["SH_HOLD"]] = 1
    st[sh + lab.sym["SH_SHIELD"]] = 2
    st[sh + lab.sym["SH_GUN"]] = 1
    st[sh + lab.sym["SH_DRIVE"]] = 2
    st[sh + lab.sym["SH_SCANNER"]] = 1
    st[sh + lab.sym["SH_REPC"]] = 3
    st[sh + lab.sym["SH_REPD"]] = 2
    for i, v in enumerate((3, 1, 2, 0, 4)):
        st[sh + lab.sym["SH_GOODS"] + i] = v
    st[sh + lab.sym["SH_FLAGS"]] = 0x07  # bits 0-2 set -> next lead is bit 3 (Lantern Reach)
    put_job(lab, 0, 3, 12, 150, units=2)  # D-13
    put_job(lab, 1, 5, 5, 160, units=1)   # F-6
    put_job(lab, 2, 8, 3, 155, units=2)   # I-4

    while lab.z("qsel") <= lab.z("qr_n"):
        lab.press("R")
    lab.press(fire=True)
    lab.until(lab.bridge_ready, 200, "upgraded Bridge with 3 jobs")
    got1 = [lab.text(y) for y in range(0, 80, 8)]
    want1 = [
        as_seen("BRIDGE D142 $ACE1".ljust(24)),
        as_seen("CR 12345 LEGEND".ljust(24)),
        as_seen("FUEL 27/30 HULL 17/20".ljust(24)),
        as_seen("HOLD 15/30 RNG 8".ljust(24)),
        as_seen("UP T1 H1 S2 G1 D2 C1".ljust(24)),
        as_seen("REP CONCORD 3 DRIFT 2".ljust(24)),
        as_seen("CARGO G3 O1 P2 M0 L4".ljust(24)),
        as_seen("J D-13/150 F-6/160 I-4/1".ljust(24)),  # clips cleanly at 24 cols
        as_seen("ORRY: LANTERN L-6 2PARTS".ljust(24)),
        as_seen("> BACK    SAVE    REPORT".ljust(24)),
    ]
    r.append((got1 == want1, "Bridge upgraded state + 3 jobs + ORRY lead match"
              + ("" if got1 == want1 else f": diff {[(i, g.strip(), w.strip()) for i, (g, w) in enumerate(zip(got1, want1)) if g != w]}")))

    # SELECT on Bridge jumps straight to Chart
    lab.press(select=True)
    lab.until(lab.chart_ready, 900, "Chart from Bridge SELECT")
    r.append((lab.z("room") == ROOM_CHART, "SELECT on Bridge jumps straight to Chart"))
    lab.finish(r)


def test_chart_signposting(r):
    lab = Rom()
    lab.boot()

    # 1. Active job to uncharted B-3 (1, 2) and charted F-6 (5, 5)
    put_job(lab, 0, 1, 2, 20)
    put_job(lab, 1, 5, 5, 25)
    seen_b3 = set()
    for _ in range(36):
        lab.frame()
        seen_b3.add(dot_lit(lab, 1, 2))
    r.append((seen_b3 == {False, True}, f"active job destination B-3 pulses on CkDots ({seen_b3})"))

    # Cursor on uncharted B-3 -> CHART B-3 JOB
    lab.poke("curx", 1)
    lab.poke("cury", 2)
    lab.poke("ldirty", 3)
    lab.until(lab.chart_ready, 120, "B-3 job text")
    t_b3 = lab.text(lab.sym["ST_ROW"])
    r.append((t_b3 == as_seen("CHART B-3 JOB".ljust(24)), f"uncharted job label: \"{t_b3.strip()}\""))

    # Cursor on charted F-6 (in range from H-9, dist=3) -> CHART F-6 IN RANGE JOB
    lab.poke("curx", 5)
    lab.poke("cury", 5)
    lab.poke("ldirty", 3)
    lab.until(lab.chart_ready, 120, "F-6 job text")
    t_f6 = lab.text(lab.sym["ST_ROW"])
    r.append((t_f6 == as_seen("CHART F-6 IN RANGE JOB".ljust(24)), f"charted job label: \"{t_f6.strip()}\""))

    # 2. Beacon tag on Chart overlay: F-8 (5, 7) is a Concord beacon, dist=2
    lab.poke("curx", 5)
    lab.poke("cury", 7)
    lab.poke("ldirty", 3)
    lab.until(lab.chart_ready, 120, "F-8 beacon text")
    t_f8 = lab.text(lab.sym["ST_ROW"])
    r.append((t_f8 == as_seen("CHART F-8 IN RANGE BCN".ljust(24)), f"charted beacon label: \"{t_f8.strip()}\""))

    # 3. Discovered rumour site in BANK_EXT DISCOVERED: E-2 MARROW (written index 14, pos (4, 1))
    b6 = lab.m.e3ram[lab.sym["BANK_EXT"]]
    b6[lab.sym["DISCOVERED"] + (14 >> 3)] |= 0x80 >> (14 & 7)
    seen_e2 = set()
    for _ in range(40):
        lab.frame()
        seen_e2.add(dot_lit(lab, 4, 1))
    r.append((seen_e2 == {False, True}, f"discovered site E-2 pulses on CkDots ({seen_e2})"))

    lab.poke("curx", 4)
    lab.poke("cury", 1)
    lab.poke("ldirty", 3)
    lab.until(lab.chart_ready, 120, "E-2 site text")
    t_e2 = lab.text(lab.sym["ST_ROW"])
    r.append((t_e2 == as_seen("CHART E-2 SITE".ljust(24)), f"uncharted discovered site label: \"{t_e2.strip()}\""))

    # 4. News overlay (ovl == 2): lit beacon F-8 fast-pulses, charted dark beacon L-6 slow-pulses
    st = lab.m.e3ram[lab.sym["STATE"]]
    lx, ly = GAL.LANTERN_POS  # L-6 (11, 5), dark at start (LIT = $0F)
    q_l6 = ly * 16 + lx
    st[lab.sym["CHARTED"] + (q_l6 >> 3)] |= 0x80 >> (q_l6 & 7)
    lab.press(select=True)  # Danger
    lab.until(lab.chart_ready, 600, "Danger overlay")
    lab.press(select=True)  # News
    lab.until(lab.chart_ready, 900, "News overlay")
    seen_f8, seen_l6 = set(), set()
    for _ in range(70):
        lab.frame()
        seen_f8.add(dot_lit(lab, 5, 7))
        seen_l6.add(dot_lit(lab, lx, ly))
    r.append((seen_f8 == {False, True} and seen_l6 == {False, True},
              f"News overlay pulses lit beacon F-8 ({seen_f8}) and dark charted L-6 ({seen_l6})"))

    # 5. Worst-case VBLANK stress: all 24 sites discovered + 3 active jobs across Chart and News overlays
    put_job(lab, 2, 8, 3, 25)
    b6[lab.sym["DISCOVERED"] + 0] = 0xFF
    b6[lab.sym["DISCOVERED"] + 1] = 0xFF
    b6[lab.sym["DISCOVERED"] + 2] = 0xFF
    lab.frames(40)  # News overlay with 3 jobs + 6 beacons
    lab.press(select=True)  # Market
    lab.until(lab.chart_ready, 600, "Market overlay")
    lab.press(select=True)  # Chart
    lab.until(lab.chart_ready, 600, "Chart overlay")
    lab.frames(40)  # Chart overlay with 3 jobs + 24 discovered sites
    clear_jobs(lab)
    lab.finish(r)


def main():
    r = []
    test_title_and_options(r)
    test_bridge(r)
    test_chart_signposting(r)
    report(r)


if __name__ == "__main__":
    main()
