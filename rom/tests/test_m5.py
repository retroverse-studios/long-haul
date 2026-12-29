"""M5: 4-place Port Hub & scenes, Orbit SCAN, Raiders on jump (exact model
match), Bar Rumours, Story Contacts (Dealer, Ninefold, Scholar, Drift Reader),
and dynamic Bar Confrontations (Drift Standoff, Concord Patrol, Wager, Salvager).

    python3 tests/test_m5.py          (make test)
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "tools"))

from rig import (
    GAL, GM, ROOM_CARD, ROOM_CHART, ROOM_ORBIT, ROOM_PORT, ROOM_QUAD, ROOM_TITLE,
    SEED, Rom, as_seen, report, ship,
)
from model import market as M
from model import rng
import port_pic as PP                    # noqa: E402
import card_pic as CP                    # noqa: E402
import test_port as TP                   # noqa: E402


def light_dots(spec):
    lc, lt, lb, lr = spec
    return {(x, y) for y in range(lt, lt + lr)
            for x in range(lc * 8, lc * 8 + 8) if lb & (0x80 >> (x % 8))}


def test_port_hub_scenes(r):
    lab = Rom()
    g = GM.Game(SEED)
    lab.boot()
    lab.look(7, 8)  # H-9 TOLLGATE
    lab.press(fire=True)
    lab.until(lambda: TP.ready(lab, ROOM_ORBIT), 300, "orbit")
    lab.press(fire=True)
    p = TP.Port(lab, g, r)
    lab.until(p.ready, 300, "concourse")

    # Verify all 4 Port Hub places & exact pictures
    scenes = [
        (0, None, PP.pic_dock(), 16, "Concourse (PortPic)"),
        (1, TP.PI_HUB_EXCH, PP.pic_exchange(), 16, "Exchange (ExchPic)"),
        (2, TP.PI_HUB_SERV, PP.pic_yard(), 8, "Services (YardPic)"),
        (3, TP.PI_HUB_BAR, PP.pic_bar(), 32, "Bar (BarPic)"),
    ]
    for place, hub_item, (base_lit, lspec), mask, label in scenes:
        if hub_item is not None:
            p.go(hub_item)
            lab.press(fire=True)
            lab.until(p.ready, 300, f"enter {label}")
        ld = light_dots(lspec)
        seen = set()
        ok = True
        for _ in range(mask * 2 + 4):
            got = {(x, y) for x, y in lab.picture() if y < 64}
            on = bool(lab.z("frame") & mask)
            want = base_lit | (ld if on else set())
            if got != want:
                ok = False
                break
            seen.add(on)
            lab.frames(1)
        r.append((ok and seen == {True, False} and lab.z("pplace") == place,
                  f"Port Hub {label}: picture & light exact (place {lab.z('pplace')})"))
        if place != 0:
            p._step_to(TP.PI_BACK)
            lab.press(fire=True)
            lab.until(p.ready, 300, "back to concourse")

    # SELECT shortcut in Port undocks straight to Chart
    lab.press(select=True)
    lab.until(lab.chart_ready, 900, "SELECT in Port -> Chart")
    r.append((lab.z("room") == ROOM_CHART and ship(lab)["dock"] == 0xFF,
              "SELECT in Port undocks straight to Chart"))
    lab.finish(r)


def test_orbit_scan(r):
    lab = Rom()
    g = GM.Game(SEED)
    lab.boot()
    lab.look(7, 8)  # H-9 TOLLGATE
    lab.press(fire=True)
    lab.until(lambda: TP.ready(lab, ROOM_ORBIT), 300, "orbit Tollgate")

    # Market world without scanner: right twice -> SCAN -> "SCAN: NEED SCANNER"
    lab.press("R")
    lab.press("R")
    lab.until(lambda: TP.ready(lab, ROOM_ORBIT), 120, "SCAN choice")
    r.append((lab.text(lab.sym["KN_ROW"]) == as_seen(" DOCK   LEAVE  >SCAN".ljust(24)),
              f"Orbit menu offers SCAN: \"{lab.text(lab.sym['KN_ROW']).strip()}\""))
    lab.press(fire=True)
    lab.until(lambda: TP.ready(lab, ROOM_ORBIT), 120, "need scanner text")
    r.append((lab.text(lab.sym["ST_ROW"]) == as_seen("SCAN: NEED SCANNER".ljust(24)) and lab.z("day") == 1,
              f"SCAN without scanner (0 days): \"{lab.text(lab.sym['ST_ROW']).strip()}\""))

    # Give ship SCANNER upgrade and scan Tollgate -> live prices match model!
    st = lab.m.e3ram[lab.sym["STATE"]]
    st[lab.sym["SHIP"] + lab.sym["SH_SCANNER"]] = 1
    lab.press(fire=True)
    lab.until(lambda: lab.m.e3ram[lab.sym["BANK_EXT"]][lab.sym["EXT_SCAN_STEP"]] == 0x82
              and TP.ready(lab, ROOM_ORBIT), 200, "orbital price scan")
    home = GAL.written_world(SEED, "TOLLGATE")
    want_p = " ".join(f"{'GOPML'[gd]}{g.price(home, gd)}" for gd in range(M.N_GOODS) if any(M.trades(home, gd)))
    got_p = lab.text(lab.sym["ST_ROW"]).strip()
    r.append((got_p == want_p and lab.z("day") == 1,
              f"SCAN with scanner matches model prices (0 days): \"{got_p}\" (want \"{want_p}\")"))

    # Leave orbit, scan wild world CINDER (A-11, (0, 10)) -> shows beacon clue & sets DISCOVERED bit 18
    lab.press("L")  # LEAVE
    lab.press(fire=True)
    lab.until(lambda: TP.ready(lab, ROOM_QUAD), 200, "quadrant")
    lab.back()
    lab.look(0, 10)  # A-11 CINDER
    lab.press(fire=True)
    lab.until(lambda: TP.ready(lab, ROOM_ORBIT), 200, "orbit Cinder")
    lab.press("R")  # toggle LEAVE -> SCAN
    lab.press(fire=True)
    lab.until(lambda: TP.ready(lab, ROOM_ORBIT), 120, "Cinder scan")
    b6 = lab.m.e3ram[lab.sym["BANK_EXT"]]
    disc_18 = bool(b6[lab.sym["DISCOVERED"] + (18 >> 3)] & (0x80 >> (18 & 7)))
    r.append((lab.text(lab.sym["ST_ROW"]) == as_seen("DARK BEACON: 2 PARTS".ljust(24)) and disc_18,
              f"Wild Orbit SCAN on Cinder: \"{lab.text(lab.sym['ST_ROW']).strip()}\", DISCOVERED bit={disc_18}"))
    lab.finish(r)


def find_raider_jump(seed):
    """Find a Drift quadrant (x, y) and day where M.raiders > 0 and Coin hits RAID_FIND."""
    gal = GAL.galaxy(seed)
    coin0 = rng.Coin(seed ^ 0x5A5A)
    for y in range(16):
        for x in range(1, 15):
            q = gal[y][x]
            if q.blind or q.danger == 0:
                continue
            for day in range(2, 40):
                st = M.raiders(seed, (x, y), q.danger, day)
                if st:
                    c = rng.Coin(coin0.s)
                    if c.chance(GM.RAID_FIND):
                        return (x, y), day, st
    raise AssertionError("no raider encounter found")


def test_raiders_against_model(r):
    (rx, ry), day, strength = find_raider_jump(SEED)

    # 1. Jump into raider quadrant and PAY (choice 0)
    lab = Rom()
    lab.boot()
    g = GM.Game(SEED)
    g.pos = (rx - 1, ry)
    g.day = day - 1
    lab.poke("shipx", rx - 1)
    lab.poke("shipy", ry)
    lab.poke("curx", rx)
    lab.poke("cury", ry)
    lab.poke("day", (day - 1) & 0xFF)
    lab.poke("day", (day - 1) >> 8, 1)
    lab.press(fire=True)  # jump 1 quadrant right -> arrives on `day`
    g.act(("jump", (rx, ry)))
    lab.until(lab.card_ready, 600, "raider card on arrival")
    r.append((g.card == ("raid", strength) and lab.z("cid") == 0 and lab.z("carg") == strength
              and lab.text(48) == as_seen(f"RAIDERS! STRENGTH {strength}".ljust(24)),
              f"Raider card triggered on jump to {GAL.code(rx, ry)} day {day}: \"{lab.text(48).strip()}\""))

    # Verify CardPicRaid pixels in top 48 rows
    r_lit, r_lspec = CP.pic_raid()
    r_ld = light_dots(r_lspec)
    got_pic = {(x, y) for x, y in lab.picture() if y < 48}
    on = bool(lab.z("frame") & 8)
    r.append((got_pic == (r_lit | (r_ld if on else set())),
              "CardPicRaid 96x48 illustration matches card_pic.py"))

    # Pay (choice 0)
    lab.press(fire=True)
    lab.until(lab.card_ready, 200, "raider paid outcome")
    g.act(("answer", 0))
    r.append((ship(lab)["credit"] == g.credit and lab.text(56) == as_seen(f"PAID {40 * strength} CR - PASSED".ljust(24)),
              f"Raider PAY matches model: CR {ship(lab)['credit']} == {g.credit}, \"{lab.text(56).strip()}\""))
    lab.press(fire=True)  # continue -> Quadrant (must NOT re-trigger raid!)
    lab.until(lab.quad_ready, 300, "quadrant after raid")
    r.append((lab.z("room") == ROOM_QUAD, "Continue after raid returns cleanly to Quadrant"))
    lab.finish(r)

    # 2. Same jump -> FIGHT (choice 1), verified bit-for-bit against model!
    lab2 = Rom()
    lab2.boot()
    g2 = GM.Game(SEED)
    g2.pos = (rx - 1, ry)
    g2.day = day - 1
    lab2.poke("shipx", rx - 1)
    lab2.poke("shipy", ry)
    lab2.poke("curx", rx)
    lab2.poke("cury", ry)
    lab2.poke("day", (day - 1) & 0xFF)
    lab2.poke("day", (day - 1) >> 8, 1)
    lab2.press(fire=True)
    g2.act(("jump", (rx, ry)))
    lab2.until(lab2.card_ready, 600, "raider card for fight")
    lab2.press("D")  # select FIGHT (choice 1)
    lab2.until(lab2.card_ready, 120, "fight selected")
    lab2.press(fire=True)
    lab2.until(lab2.card_ready, 200, "fight outcome")
    g2.act(("answer", 1))
    s2 = ship(lab2)
    r.append((s2["credit"] == g2.credit and s2["hull"] == g2.hull and s2["xp"] == g2.xp and s2["coin"] == g2.coin.s,
              f"Raider FIGHT bit-exact vs model: CR {s2['credit']}/{g2.credit} HULL {s2['hull']}/{g2.hull} "
              f"XP {s2['xp']}/{g2.xp} COIN ${s2['coin']:04X}/${g2.coin.s:04X}"))
    lab2.press(fire=True)
    lab2.until(lab2.quad_ready, 300, "quadrant after fight")

    # 3. Drift rep 3 immunity: jump to exact same raider quadrant skips raid!
    lab2.back()
    st2 = lab2.m.e3ram[lab2.sym["STATE"]]
    st2[lab2.sym["SHIP"] + lab2.sym["SH_REPD"]] = 3
    lab2.poke("shipx", rx - 1)
    lab2.poke("shipy", ry)
    lab2.poke("curx", rx)
    lab2.poke("cury", ry)
    lab2.poke("day", (day - 1) & 0xFF)
    lab2.poke("day", (day - 1) >> 8, 1)
    lab2.press(fire=True)
    lab2.until(lab2.quad_ready, 600, "quadrant with Drift rep 3")
    r.append((lab2.z("room") == ROOM_QUAD, "Drift rep 3 skips raider card on jump"))
    lab2.finish(r)


def test_bar_rumours_and_people(r):
    lab = Rom()
    g = GM.Game(SEED)
    lab.boot()
    p = TP.Port(lab, g, r)

    # 1. Tollgate Bar: buy a Rumour (30 CR -> pins CHANDLERY C-8, +2 XP)
    lab.look(7, 8)
    lab.press(fire=True)
    lab.until(lambda: TP.ready(lab, ROOM_ORBIT), 300, "orbit Tollgate")
    lab.press(fire=True)
    lab.until(p.ready, 300, "Tollgate concourse")
    p.go(TP.PI_RUMOUR)
    lab.press(fire=True)
    lab.until(lab.card_ready, 300, "rumour card")
    r.append((lab.text(48) == as_seen("BAR RUMOUR TIP".ljust(24)),
              f"Bar Rumour card opens: \"{lab.text(48).strip()}\""))
    lab.press(fire=True)  # buy rumour 30 CR
    lab.until(lab.card_ready, 200, "rumour outcome")
    b6 = lab.m.e3ram[lab.sym["BANK_EXT"]]
    disc_8 = bool(b6[lab.sym["DISCOVERED"] + 1] & 0x80)  # bit 8 = CHANDLERY C-8
    r.append((disc_8 and ship(lab)["credit"] == 370 and ship(lab)["xp"] == 2
              and lab.text(56) == as_seen("PINNED: CHANDLERY C-8".ljust(24)),
              f"Rumour bought: \"{lab.text(56).strip()}\", CR {ship(lab)['credit']}, XP {ship(lab)['xp']}"))
    lab.press(fire=True)  # continue -> returns straight to Bar (pplace 3)!
    lab.until(p.ready, 300, "return to Bar after rumour")
    r.append((lab.z("room") == ROOM_PORT and lab.z("pplace") == 3,
              f"Card returns straight to Port Bar (pplace {lab.z('pplace')})"))

    # 2. Tollgate Bar TALK: dynamic encounter first time, QUIET second time same day
    p.go(TP.PI_TALK)
    lab.press(fire=True)
    lab.until(lab.card_ready, 300, "first bar talk")
    first_cid = lab.z("cid")
    lab.press(fire=True)  # choose option 0
    lab.until(lab.card_ready, 200, "first bar talk outcome")
    lab.press(fire=True)
    lab.until(p.ready, 300, "return to Bar")
    p.go(TP.PI_TALK)
    lab.press(fire=True)
    lab.until(lab.card_ready, 300, "second bar talk same day")
    r.append((first_cid in (6, 7, 8, 9) and lab.z("cid") == 10
              and lab.text(56) == as_seen("NOBODY NEW TODAY".ljust(24)),
              f"Bar TALK: 1st encounter cid={first_cid}, 2nd same-day cid={lab.z('cid')} (QUIET)"))
    lab.press(fire=True)
    lab.until(p.ready, 300, "return to Bar")

    # 3. Story contacts: Kestrel Station (Dealer) -> Ninefold (Dock Hand) -> Saltmarch (Drift Reader)
    lab.press(select=True)
    lab.until(lab.chart_ready, 900, "chart")
    # Kestrel Station (E-10, (4, 9))
    lab.look(4, 9)
    lab.press(fire=True)
    lab.until(lambda: TP.ready(lab, ROOM_ORBIT), 300, "orbit Kestrel")
    lab.press(fire=True)
    lab.until(p.ready, 300, "Kestrel concourse")
    p.go(TP.PI_TALK)
    lab.press(fire=True)
    lab.until(lab.card_ready, 300, "Dealer card")
    ok_dlr = lab.z("cid") == 2 and lab.text(48) == as_seen("DEALER: TORN LOG PAGE".ljust(24))
    lab.press(fire=True)  # buy torn log 150 CR
    lab.until(lab.card_ready, 200, "Dealer outcome")
    ok_dlr &= bool(ship(lab)["flags"] & 1) and lab.text(56) == as_seen("LOG BOUGHT! CHECK I-4".ljust(24))
    r.append((ok_dlr, f"Kestrel Station Dealer: flags=${ship(lab)['flags']:02X}, \"{lab.text(56).strip()}\""))
    lab.press(fire=True)
    lab.until(p.ready, 300, "back to Kestrel Bar")
    lab.press(select=True)
    lab.until(lab.chart_ready, 900, "chart")

    # Ninefold (I-4, (8, 3))
    lab.look(8, 3)
    lab.press(fire=True)
    lab.until(lambda: TP.ready(lab, ROOM_ORBIT), 300, "orbit Ninefold")
    lab.press(fire=True)
    lab.until(p.ready, 300, "Ninefold concourse")
    p.go(TP.PI_TALK)
    lab.press(fire=True)
    lab.until(lab.card_ready, 300, "Ninefold card")
    ok_nin = lab.z("cid") == 3
    lab.press(fire=True)
    lab.until(lab.card_ready, 200, "Ninefold outcome")
    disc_14 = bool(b6[lab.sym["DISCOVERED"] + (14 >> 3)] & (0x80 >> (14 & 7)))  # MARROW E-2
    ok_nin &= bool(ship(lab)["flags"] & 2) and disc_14
    r.append((ok_nin, f"Ninefold Witness: flags=${ship(lab)['flags']:02X}, pinned Marrow E-2={disc_14}"))
    lab.press(fire=True)
    lab.until(p.ready, 300, "back to Ninefold Bar")
    lab.press(select=True)
    lab.until(lab.chart_ready, 900, "chart")

    # Saltmarch (D-13, (3, 12)) Drift Reader alternate (needs bit 3 beacon + 300 CR)
    st = lab.m.e3ram[lab.sym["STATE"]]
    st[lab.sym["SHIP"] + lab.sym["SH_FLAGS"]] = 0x0F
    st[lab.sym["SHIP"] + lab.sym["SH_CREDIT"]] = 500 & 0xFF
    st[lab.sym["SHIP"] + lab.sym["SH_CREDIT"] + 1] = 500 >> 8
    lab.look(3, 12)
    lab.press(fire=True)
    lab.until(lambda: TP.ready(lab, ROOM_ORBIT), 300, "orbit Saltmarch")
    lab.press(fire=True)
    lab.until(p.ready, 300, "Saltmarch concourse")
    p.go(TP.PI_TALK)
    lab.press(fire=True)
    lab.until(lab.card_ready, 300, "Drift Reader card")
    ok_dr = lab.z("cid") == 5
    lab.press(fire=True)  # pay 300 CR to decode
    lab.until(lab.card_ready, 200, "Drift Reader outcome")
    disc_21 = bool(b6[lab.sym["DISCOVERED"] + (21 >> 3)] & (0x80 >> (21 & 7)))  # LAST LIGHT N-6
    ok_dr &= bool(ship(lab)["flags"] & 0x10) and ship(lab)["credit"] == 200 and disc_21
    r.append((ok_dr, f"Saltmarch Drift Reader: flags=${ship(lab)['flags']:02X}, CR {ship(lab)['credit']}, pinned N-6={disc_21}"))
    lab.press(fire=True)
    lab.until(p.ready, 300, "back to Saltmarch Bar")
    lab.finish(r)


def main():
    r = []
    test_port_hub_scenes(r)
    test_orbit_scan(r)
    test_raiders_against_model(r)
    test_bar_rumours_and_people(r)
    report(r)


if __name__ == "__main__":
    main()
