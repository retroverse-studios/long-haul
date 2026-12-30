"""M6: The Search — dark beacon relighting (Cinder A-11, early & story Lantern
Reach L-6), wild/edge waypoints (Marrow E-2, Last Light N-6, Threshold L-3),
unsealing & entering the Blind Spot (M-4), illustrated 96x48 cut scenes, and
both endings (SEAL & OPEN) with final voyage summary.

    python3 tests/test_m6.py          (make test)
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "tools"))

from rig import (
    GAL, GM, ROOM_CHART, ROOM_ORBIT, ROOM_QUAD, ROOM_SCENE, ROOM_TITLE,
    SEED, Rom, as_seen, report, ship,
)
import scene_pic as SP                   # noqa: E402
import test_port as TP                   # noqa: E402


def light_dots(spec):
    lc, lt, lb, lr = spec
    return {(x, y) for y in range(lt, lt + lr)
            for x in range(lc * 8, lc * 8 + 8) if lb & (0x80 >> (x % 8))}


def pic_ok(lab, pic_fn, mask):
    base, lspec = pic_fn()
    ld = light_dots(lspec)
    seen = set()
    for _ in range(mask * 2 + 4):
        got = {(x, y) for x, y in lab.picture() if y < 48}
        on = bool(lab.z("frame") & mask)
        if got != (base | (ld if on else set())):
            return False
        seen.add(on)
        lab.frames(1)
    return seen == {True, False}


def is_charted(lab, x, y):
    st = lab.m.e3ram[lab.sym["STATE"]]
    q = y * 16 + x
    return bool(st[lab.sym["CHARTED"] + (q >> 3)] & (0x80 >> (q & 7)))


def radius2_ok(lab, cx, cy):
    """Every non-blind quadrant within Chebyshev distance <= 2 of (cx, cy) is charted,
    and no blind quadrant was charted."""
    for y in range(16):
        for x in range(16):
            if GAL.dist((x, y), (cx, cy)) <= 2:
                if (x, y) in GAL.BLIND:
                    if is_charted(lab, x, y):
                        return False
                elif not is_charted(lab, x, y):
                    return False
    return True


def scan_wild_world(lab, x, y):
    """From Chart: look at (x, y), orbit world 0, select SCAN, and press Fire."""
    lab.look(x, y)
    lab.press(fire=True)
    lab.until(lambda: TP.ready(lab, ROOM_ORBIT), 300, f"orbit {GAL.code(x, y)}")
    lab.press("R")  # non-market: LEAVE -> SCAN
    lab.press(fire=True)


def test_beacons_and_waypoints(r):
    lab = Rom()
    lab.boot()
    st = lab.m.e3ram[lab.sym["STATE"]]
    sh = lab.sym["SHIP"]

    # 1. Cinder (A-11, (0, 10)): relight dark Drift beacon with 2 parts
    st[sh + lab.sym["SH_GOODS"] + 2] = 4  # 4 parts (2 for Cinder, 2 for Lantern Reach)
    scan_wild_world(lab, 0, 10)
    lab.until(lab.scene_ready, 300, "Cinder cut scene")
    ok_pic = pic_ok(lab, SP.pic_beacon, 8)
    s = ship(lab)
    lit = st[lab.sym["LIT"]]
    r.append((ok_pic and lab.z("scid") == 2 and s["goods"][2] == 2 and (lit & 0x20)
              and s["rep_d"] == 0 and s["xp"] == 15 and radius2_ok(lab, 0, 10)
              and lab.text(48) == as_seen("CINDER A-11: BEACON ON".ljust(24)),
              f"Cinder A-11 relit: pic={ok_pic}, parts={s['goods'][2]}, LIT=${lit:02X}, rep_d={s['rep_d']}, xp={s['xp']}"))
    lab.press(fire=True)
    lab.until(lab.quad_ready, 300, "quadrant after Cinder")
    lab.back()

    # 2. Early Lantern Reach (L-6, (11, 5)): relight BEFORE follower1 -> -2 parts, LIT |= $10, rep_c-1, +15 XP
    scan_wild_world(lab, 11, 5)
    lab.until(lab.scene_ready, 300, "early Lantern Reach scene")
    s = ship(lab)
    lit = st[lab.sym["LIT"]]
    r.append((lab.z("scid") == 1 and s["goods"][2] == 0 and (lit & 0x10)
              and s["rep_c"] == 1 and s["xp"] == 30 and (s["flags"] & 8) == 0
              and radius2_ok(lab, 11, 5),
              f"Early Lantern Reach relit: parts={s['goods'][2]}, LIT=${lit:02X}, rep_c={s['rep_c']}, xp={s['xp']}"))
    lab.press(fire=True)
    lab.until(lab.quad_ready, 300, "quadrant after early Lantern")
    lab.back()

    # 3. WP 3: Marrow (E-2, (4, 1)) with lastport (bit 1) + shield 1 -> sets follower1 (bit 2), +25 XP
    st[sh + lab.sym["SH_FLAGS"]] = 0x03  # log + lastport
    st[sh + lab.sym["SH_SHIELD"]] = 1
    scan_wild_world(lab, 4, 1)
    lab.until(lab.scene_ready, 300, "Marrow cut scene")
    ok_wrk = pic_ok(lab, SP.pic_wreck, 16)
    s = ship(lab)
    b6 = lab.m.e3ram[lab.sym["BANK_EXT"]]
    pin_l6 = bool(b6[lab.sym["DISCOVERED"] + (9 >> 3)] & (0x80 >> (9 & 7)))
    r.append((ok_wrk and lab.z("scid") == 0 and (s["flags"] & 4) and s["xp"] == 55 and pin_l6
              and lab.text(48) == as_seen("MARROW E-2: THE WRECK".ljust(24)),
              f"WP3 Marrow E-2: pic={ok_wrk}, flags=${s['flags']:02X}, xp={s['xp']}, pinned L-6={pin_l6}"))
    lab.press(fire=True)
    lab.until(lab.quad_ready, 300, "quadrant after Marrow")
    lab.back()

    # 4. WP 4: revisit already-lit Lantern Reach with 0 parts -> completes beacon (bit 3) for 0 parts, +25 XP
    scan_wild_world(lab, 11, 5)
    lab.until(lab.scene_ready, 300, "WP4 Lantern Reach scene")
    s = ship(lab)
    r.append((lab.z("scid") == 1 and (s["flags"] & 8) and s["xp"] == 80,
              f"WP4 Lantern Reach (already lit, 0 parts): flags=${s['flags']:02X}, xp={s['xp']}"))
    lab.press(fire=True)
    lab.until(lab.quad_ready, 300, "quadrant after WP4")
    lab.back()

    # 5. WP 6: Last Light (N-6, (13, 5)) with scholar (bit 4) -> sets follower2 (bit 5), +30 XP
    st[sh + lab.sym["SH_FLAGS"]] = 0x1F
    scan_wild_world(lab, 13, 5)
    lab.until(lab.scene_ready, 300, "Last Light cut scene")
    s = ship(lab)
    pin_l3 = bool(b6[lab.sym["DISCOVERED"] + (20 >> 3)] & (0x80 >> (20 & 7)))
    r.append((lab.z("scid") == 3 and (s["flags"] & 0x20) and s["xp"] == 110 and pin_l3
              and lab.text(48) == as_seen("LAST LIGHT N-6: MESSAGE".ljust(24)),
              f"WP6 Last Light N-6: flags=${s['flags']:02X}, xp={s['xp']}, pinned L-3={pin_l3}"))
    lab.press(fire=True)
    lab.until(lab.quad_ready, 300, "quadrant after Last Light")
    lab.back()

    # 6. WP 7: Threshold (L-3, (11, 2)) with drive 2 -> sets edge (bit 6, unseals Blind Spot!), +30 XP
    st[sh + lab.sym["SH_DRIVE"]] = 2
    scan_wild_world(lab, 11, 2)
    lab.until(lab.scene_ready, 300, "Threshold cut scene")
    ok_edg = pic_ok(lab, SP.pic_edge, 8)
    s = ship(lab)
    r.append((ok_edg and lab.z("scid") == 4 and (s["flags"] & 0x40) and s["xp"] == 140
              and lab.text(64) == as_seen("BLIND SPOT M-4 UNSEALED".ljust(24)),
              f"WP7 Threshold L-3: pic={ok_edg}, flags=${s['flags']:02X}, xp={s['xp']}"))
    lab.press(fire=True)
    lab.until(lab.quad_ready, 300, "quadrant after Threshold")
    lab.back()

    # 7. Chart now reads "CHART M-4 OPEN" and shows J1 from L-3!
    lab.poke("curx", 12)
    lab.poke("cury", 3)
    lab.poke("ldirty", 3)
    lab.until(lab.chart_ready, 120, "M-4 open text")
    l1 = lab.text(lab.sym["ST_ROW"])
    l2 = lab.text(lab.sym["KN_ROW"])
    r.append((l1 == as_seen("CHART M-4 OPEN".ljust(24)) and "J1" in l2,
              f"Blind Spot unsealed on Chart: \"{l1.strip()}\" / \"{l2.strip()}\""))

    # 8. Enter M-4 -> Finale choice -> SEAL ending + stats -> Title!
    lab.press(fire=True)
    lab.until(lab.scene_ready, 300, "Blind Spot finale choice")
    r.append((lab.z("scid") == 5 and lab.text(48) == as_seen("INSIDE: CARTOGRAPHER LOG".ljust(24))
              and lab.text(64) == as_seen("> SEAL THE SECTOR".ljust(24)),
              f"Inside Blind Spot: \"{lab.text(48).strip()}\" / \"{lab.text(64).strip()}\""))
    lab.press(fire=True)  # choose SEAL (ssel == 0)
    lab.until(lab.scene_ready, 300, "SEAL ending scene")
    ok_seal = pic_ok(lab, SP.pic_seal, 32)
    r.append((ok_seal and lab.z("scid") == 6 and lab.text(48) == as_seen("YOU TAKE THE VIGIL ON.".ljust(24)),
              f"SEAL ending scene: pic={ok_seal}, \"{lab.text(48).strip()}\""))
    lab.press(fire=True)  # advance to voyage summary
    lab.until(lab.scene_ready, 300, "SEAL voyage summary")
    r.append((lab.text(48) == as_seen("THE SEAL HOLDS - FIN".ljust(24))
              and "$ACE1" in lab.text(64) and "BCN 6/6" in lab.text(72),
              f"SEAL summary: \"{lab.text(48).strip()}\" | \"{lab.text(64).strip()}\" | \"{lab.text(72).strip()}\""))
    lab.press(fire=True)  # the report, and from there a fresh Title
    lab.until(lab.code_ready, 400, "the report")
    lab.press(fire=True)
    lab.until(lab.title_ready, 200, "Title after SEAL ending")
    r.append((lab.z("room") == ROOM_TITLE and lab.z("hasgame") == 0,
              "SEAL ending: the report, and then a fresh Title (hasgame=0)"))
    lab.finish(r)


def test_open_ending(r):
    lab = Rom()
    lab.boot()
    st = lab.m.e3ram[lab.sym["STATE"]]
    sh = lab.sym["SHIP"]
    st[sh + lab.sym["SH_FLAGS"]] = 0x7F  # all 7 spine flags set (edge unseals M-4)
    lab.poke("shipx", 11)
    lab.poke("shipy", 3)
    lab.poke("curx", 12)
    lab.poke("cury", 3)
    lab.press(fire=True)  # jump into M-4
    lab.until(lab.scene_ready, 300, "Blind Spot choice for OPEN")
    lab.press("D")  # choose OPEN (ssel = 1)
    lab.until(lab.scene_ready, 200, "OPEN selected")
    lab.press(fire=True)
    lab.until(lab.scene_ready, 300, "OPEN ending scene")
    ok_open = pic_ok(lab, SP.pic_open, 8)
    r.append((ok_open and lab.z("scid") == 7 and lab.text(48) == as_seen("THE SEAL BREAKS APART.".ljust(24)),
              f"OPEN ending scene: pic={ok_open}, \"{lab.text(48).strip()}\""))
    lab.press(fire=True)  # summary
    lab.until(lab.scene_ready, 300, "OPEN voyage summary")
    r.append((lab.text(48) == as_seen("TOMORROW IS OPEN - FIN".ljust(24)) and "BCN 4/6" in lab.text(72),
              f"OPEN summary: \"{lab.text(48).strip()}\" | \"{lab.text(72).strip()}\""))
    lab.press(fire=True)
    lab.until(lab.code_ready, 400, "the report")
    lab.press(fire=True)
    lab.until(lab.title_ready, 200, "Title after OPEN ending")
    r.append((lab.z("room") == ROOM_TITLE and lab.z("hasgame") == 0,
              "OPEN ending: the report, and then a fresh Title (hasgame=0)"))
    lab.finish(r)


def main():
    r = []
    test_beacons_and_waypoints(r)
    test_open_ending(r)
    report(r)


if __name__ == "__main__":
    main()
