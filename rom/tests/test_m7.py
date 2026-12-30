"""M7 verification: Illustrated Title Screen, TIA Audio & Mute, 11 Wild Site
Discovery Rewards, Stranded / Emergency Tow, and Port 2 SaveKey 24LC256 I2C
full-state round-trip (including non-$ACE1 seed rebuild).

    python3 tests/test_m7.py             (make test)
"""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "tools"))

import title_pic  # noqa: E402
from rig import (  # noqa: E402
    GAL, ROOM_BRIDGE, ROOM_CHART, ROOM_ORBIT, ROOM_PORT, ROOM_QUAD, ROOM_SCENE, ROOM_TITLE,
    Rom, as_seen, report, ship,
)
from test_pass3 import put_job  # noqa: E402
from vcs import TIA_REG  # noqa: E402

AUDV0, AUDV1 = TIA_REG["AUDV0"], TIA_REG["AUDV1"]


class SaveKey24LC256:
    """Bit-exact open-drain I2C 24LC256 EEPROM emulator on Atari Port 2 (SWCHA/SWACNT)."""

    def __init__(self, initial=None):
        self.mem = bytearray(initial if initial is not None else b"\xFF" * 32768)
        self.state = "IDLE"
        self.prev_scl = 1
        self.prev_sda = 1
        self.sda_out = 1
        self.bit = 0
        self.shift = 0
        self.addr = 0
        self.swacnt = 0

    def update(self, scl, sda_bus):
        pscl, psda = self.prev_scl, self.prev_sda
        self.prev_scl, self.prev_sda = scl, sda_bus
        if pscl == 1 and scl == 1 and psda == 1 and sda_bus == 0:
            # START / Repeated START
            self.state = "CTRL"
            self.bit = 0
            self.shift = 0
            self.sda_out = 1
            return
        if pscl == 1 and scl == 1 and psda == 0 and sda_bus == 1:
            # STOP
            self.state = "IDLE"
            self.sda_out = 1
            return
        if pscl == 0 and scl == 1:
            # Rising edge: sample bus
            if self.state in ("CTRL", "ADDR_HI", "ADDR_LO", "WR_DATA"):
                if self.bit < 8:
                    self.shift = ((self.shift << 1) | sda_bus) & 0xFF
                    self.bit += 1
            elif self.state == "RD_ACK":
                # Master ACK (0) -> continue reading; NACK (1) -> stop
                if sda_bus == 0:
                    self.addr = (self.addr + 1) & 0x7FFF
                    self.shift = self.mem[self.addr]
                    self.bit = 0
                    self.state = "RD_NEXT"
                else:
                    self.state = "IDLE"
        elif pscl == 1 and scl == 0:
            # Falling edge: update slave SDA output
            if self.state in ("CTRL", "ADDR_HI", "ADDR_LO", "WR_DATA"):
                if self.bit == 8:
                    # 8th bit just finished -> drive ACK (or NACK if wrong device)
                    if self.state == "CTRL":
                        if self.shift == 0xA0:
                            self.sda_out = 0
                            self.state = "ACK_CTRL_WR"
                        elif self.shift == 0xA1:
                            self.sda_out = 0
                            self.state = "ACK_CTRL_RD"
                        else:
                            self.sda_out = 1
                            self.state = "IDLE"
                    elif self.state == "ADDR_HI":
                        self.addr = (self.shift & 0x7F) << 8
                        self.sda_out = 0
                        self.state = "ACK_HI"
                    elif self.state == "ADDR_LO":
                        self.addr |= self.shift
                        self.sda_out = 0
                        self.state = "ACK_LO"
                    elif self.state == "WR_DATA":
                        self.mem[self.addr] = self.shift
                        self.addr = (self.addr & 0x7FC0) | ((self.addr + 1) & 0x3F)
                        self.sda_out = 0
                        self.state = "ACK_WR"
            elif self.state == "ACK_CTRL_WR":
                self.sda_out = 1
                self.state = "ADDR_HI"
                self.bit = 0
                self.shift = 0
            elif self.state == "ACK_HI":
                self.sda_out = 1
                self.state = "ADDR_LO"
                self.bit = 0
                self.shift = 0
            elif self.state == "ACK_LO" or self.state == "ACK_WR":
                self.sda_out = 1
                self.state = "WR_DATA"
                self.bit = 0
                self.shift = 0
            elif self.state == "ACK_CTRL_RD":
                self.shift = self.mem[self.addr]
                self.bit = 0
                self.sda_out = (self.shift >> 7) & 1
                self.state = "RD_DATA"
            elif self.state == "RD_NEXT":
                self.sda_out = (self.shift >> 7) & 1
                self.state = "RD_DATA"
            elif self.state == "RD_DATA":
                self.bit += 1
                if self.bit < 8:
                    self.sda_out = (self.shift >> (7 - self.bit)) & 1
                else:
                    self.sda_out = 1  # release SDA for master ACK/NACK
                    self.state = "RD_ACK"


def attach_savekey(lab, sk):
    """Hook a SaveKey24LC256 onto lab.m's RIOT Port 2 pins ($0280 SWCHA / $0281 SWACNT)."""
    m = lab.m
    orig_read = m.read
    orig_write = m.write

    def read_hook(addr):
        a = addr & 0x1FFF
        if (a & 0x280) == 0x280 and not (a & 0x1000) and (a & 7) == 0:
            v = orig_read(addr)
            scl = 0 if (sk.swacnt & 0x08) else 1
            sda = 0 if ((sk.swacnt & 0x04) or (sk.sda_out == 0)) else 1
            return (v & 0xF3) | (scl << 3) | (sda << 2)
        return orig_read(addr)

    def write_hook(addr, v):
        a = addr & 0x1FFF
        if (a & 0x280) == 0x280 and not (a & 0x1000) and (a & 7) == 1:
            sk.swacnt = v
            scl = 0 if (v & 0x08) else 1
            sda = 0 if ((v & 0x04) or (sk.sda_out == 0)) else 1
            sk.update(scl, sda)
        return orig_write(addr, v)

    m.read = read_hook
    m.write = write_hook


def enter_orbit_scan(lab, x, y):
    """From Chart: look at (x, y), enter world 0 Orbit, select SCAN and press Fire."""
    lab.look(x, y)
    lab.press(fire=True)
    lab.until(lambda: lab.z("room") == ROOM_ORBIT and lab.z("clearing") == 0 and lab.z("qldirty") == 0,
              200, f"orbit at {GAL.code(x, y)}")
    # Non-market world starts on LEAVE (1); press R to toggle to SCAN (2)
    while lab.z("ochoice") != 2:
        lab.press("R")
    lab.press(fire=True)


def test_title_and_audio(r):
    lab = Rom()
    lab.until(lab.title_ready, 200, "illustrated title")

    # 1. Verify 96x40 illustrated Title banner pixels match tools/title_pic.py
    want_lit, (lc, lt, lb, lr) = title_pic.pic_title()
    light_pts = {(lc * 8 + b, y) for y in range(lt, lt + lr) for b in range(8)}
    got_top = {p for p in lab.picture(40) if p not in light_pts}
    want_top = {p for p in want_lit if p not in light_pts}
    r.append((got_top == want_top,
              f"TitlePic 96x40 banner matches title_pic.py ({len(got_top)} dots)"))

    # Verify animated beacon star toggles + Title cosmic ostinato plays on AUDV1
    seen_light = set()
    title_v1 = set()
    for _ in range(48):
        lab.frame()
        seen_light.add(bool(lab.picture(40) & light_pts))
        title_v1.add(lab.m.tia[AUDV1])
    r.append((seen_light == {False, True}, f"Title banner beacon star twinkles ({seen_light})"))
    r.append((any(v > 0 for v in title_v1), f"Title cosmic ostinato active on AUDV1 ({sorted(title_v1)})"))

    # 2. Mute via OPTIONS -> SOUND OFF -> verify AUDV0 == 0 and AUDV1 == 0 on Title
    lab.press("D")
    lab.press("D")
    lab.press(fire=True)
    lab.until(lab.title_ready, 160, "options")
    for _ in range(4):
        lab.press("D")
    lab.press(fire=True)  # SOUND OFF
    lab.until(lab.title_ready, 120, "sound off")
    lab.press("D")
    lab.press(fire=True)  # BACK TO TITLE
    lab.until(lab.title_ready, 160, "title muted")
    muted_v = set()
    for _ in range(40):
        lab.frame()
        muted_v.add((lab.m.tia[AUDV0], lab.m.tia[AUDV1]))
    r.append((muted_v == {(0, 0)}, f"SOUND OFF silences AUDV0/AUDV1 on Title ({muted_v})"))

    # Unmute via OPTIONS -> SOUND ON -> SET OUT
    lab.press("D")
    lab.press("D")
    lab.press(fire=True)
    lab.until(lab.title_ready, 160, "options unmute")
    for _ in range(4):
        lab.press("D")
    lab.press(fire=True)
    lab.until(lab.title_ready, 120, "sound on")
    lab.press("D")
    lab.press(fire=True)
    lab.until(lab.title_ready, 160, "title unmuted")
    lab.press(fire=True)
    lab.until(lab.chart_ready, 900, "chart")

    # 3. Jump from H-9 to I-9: verify SFX_WARP (AUDV0) and warp hum phases (AUDV1)
    lab.press("R")
    lab.press(fire=True)
    jump_v0, jump_v1_by_phase = set(), {}
    for _ in range(220):
        lab.frame()
        if lab.z("room") == ROOM_QUAD and lab.z("clearing") == 0:
            ph = lab.z("phase")
            jump_v0.add(lab.m.tia[AUDV0])
            jump_v1_by_phase.setdefault(ph, set()).add(lab.m.tia[AUDV1])
            if ph == 3 and lab.quad_ready():
                break
    r.append((any(v > 0 for v in jump_v0), f"Jump ignition SFX plays on AUDV0 ({sorted(jump_v0)})"))
    r.append((any(v > 0 for v in jump_v1_by_phase.get(0, set()))
              and any(v > 0 for v in jump_v1_by_phase.get(1, set()))
              and any(v > 0 for v in jump_v1_by_phase.get(2, set()))
              and 0 in jump_v1_by_phase.get(3, set()),
              f"Warp hum plays across DEEP/FLASH/ARRIVE and silences in CRUISE: {jump_v1_by_phase}"))
    lab.finish(r)


def test_wild_sites_and_tow(r):
    lab = Rom()
    lab.boot()
    st = lab.m.e3ram[lab.sym["STATE"]]
    sh = lab.sym["SHIP"]

    # Damage hull and burn fuel so The Lee (+5 hull) and Tinder (+4 fuel) visibly apply
    st[sh + lab.sym["SH_HULL"]] = 12
    lab.poke("fuel", 10)

    # 1. THE CHANDLERY (C-8 = 2, 7): +2 PARTS, +5 XP
    enter_orbit_scan(lab, 2, 7)
    lab.until(lab.scene_ready, 240, "Chandlery scene")
    t0, t1 = lab.text(48).strip(), lab.text(56).strip()
    s1 = ship(lab)
    r.append((lab.z("room") == ROOM_SCENE and t0 == as_seen("CHANDLERY C-8 SALVAGE")
              and s1["goods"][2] == 2 and s1["xp"] == 5,
              f"Chandlery C-8 reward: \"{t0}\" / \"{t1}\", parts={s1['goods'][2]}, xp={s1['xp']}"))
    lab.press(fire=True)
    lab.until(lab.quad_ready, 200, "quad after Chandlery")

    # Second scan on Chandlery must NOT double-reward (EXT_VISITED prevents re-claim)
    lab.press(fire=True)  # re-enter Orbit on world 0
    lab.until(lambda: lab.z("room") == ROOM_ORBIT and lab.z("clearing") == 0 and lab.z("qldirty") == 0, 200, "orbit 2")
    while lab.z("ochoice") != 2:
        lab.press("R")
    lab.press(fire=True)
    lab.until(lambda: lab.z("qldirty") == 0, 120, "second scan")
    s1b = ship(lab)
    r.append((lab.z("room") == ROOM_ORBIT and s1b["goods"][2] == 2 and s1b["xp"] == 5,
              f"Second scan on Chandlery does not double-claim (parts={s1b['goods'][2]}, xp={s1b['xp']})"))
    # Leave Orbit -> back to Chart
    while lab.z("ochoice") != 1:
        lab.press("R")
    lab.press(fire=True)
    lab.until(lab.quad_ready, 200, "quad")
    lab.back()

    # 2. COLDWELL (G-14 = 6, 13): +60 CR, +5 XP
    enter_orbit_scan(lab, 6, 13)
    lab.until(lab.scene_ready, 240, "Coldwell scene")
    s2 = ship(lab)
    r.append((s2["credit"] == 460 and s2["xp"] == 10,
              f"Coldwell G-14 reward: CR={s2['credit']}, xp={s2['xp']}"))
    lab.press(fire=True)
    lab.until(lab.quad_ready, 200, "quad after Coldwell")
    lab.back()

    # 3. PILGRIM'S REST (O-8 = 14, 7): +15 XP (ORRY memory)
    enter_orbit_scan(lab, 14, 7)
    lab.until(lab.scene_ready, 240, "Pilgrim's Rest scene")
    s3 = ship(lab)
    r.append((s3["xp"] == 25, f"Pilgrim's Rest O-8 ORRY memory: xp={s3['xp']}"))
    lab.press(fire=True)
    lab.until(lab.quad_ready, 200, "quad after Pilgrim")
    lab.back()

    # 4. DROVER'S CROSS (H-1 = 7, 0): +1 DRIFT REP, +5 XP
    enter_orbit_scan(lab, 7, 0)
    lab.until(lab.scene_ready, 240, "Drover's Cross scene")
    s4 = ship(lab)
    r.append((s4["rep_d"] == 2 and s4["xp"] == 30,
              f"Drover's Cross H-1 convoy nod: rep_d={s4['rep_d']}, xp={s4['xp']}"))
    lab.press(fire=True)
    lab.until(lab.quad_ready, 200, "quad after Drover")
    lab.back()

    # 5. TINDER (P-15 = 15, 14): +4 FUEL (10 -> 14), +5 XP
    enter_orbit_scan(lab, 15, 14)
    lab.until(lab.scene_ready, 240, "Tinder scene")
    r.append((lab.z("fuel") == 14 and ship(lab)["xp"] == 35,
              f"Tinder P-15 fuel stash: fuel={lab.z('fuel')}, xp={ship(lab)['xp']}"))
    lab.press(fire=True)
    lab.until(lab.quad_ready, 200, "quad after Tinder")
    lab.back()

    # 6. THE LEE (P-5 = 15, 4): +5 HULL (12 -> 17), +5 XP
    enter_orbit_scan(lab, 15, 4)
    lab.until(lab.scene_ready, 240, "The Lee scene")
    r.append((ship(lab)["hull"] == 17 and ship(lab)["xp"] == 40,
              f"The Lee P-5 hull patch: hull={ship(lab)['hull']}, xp={ship(lab)['xp']}"))
    lab.press(fire=True)
    lab.until(lab.quad_ready, 200, "quad after Lee")
    lab.back()

    # 7. Fuel == 0 at port quadrant H-9 -> shows NO FUEL (does NOT tow while a port is here!)
    lab.poke("shipx", 7)
    lab.poke("shipy", 8)
    lab.poke("curx", 8)
    lab.poke("cury", 8)
    lab.poke("fuel", 0)
    lab.press(fire=True)
    lab.until(lab.chart_ready, 120, "no fuel at port")
    r.append((lab.z("room") == ROOM_CHART and "NOT ENOUGH FUEL" in lab.text(lab.sym["ST_ROW"]),
              f"fuel=0 at port H-9 shows NOT ENOUGH FUEL (no tow): \"{lab.text(lab.sym['ST_ROW']).strip()}\""))

    # 8. Fuel == 0 in portless quadrant I-1 (8, 0) with credit >= 50 -> Concord Emergency Tow!
    lab.poke("shipx", 8)
    lab.poke("shipy", 0)
    lab.poke("curx", 9)
    lab.poke("cury", 0)
    lab.poke("fuel", 0)
    cr_before = ship(lab)["credit"]
    day_before = lab.z("day") | (lab.z("day", 1) << 8)
    lab.press(fire=True)
    lab.until(lab.scene_ready, 240, "Emergency Tow scene")
    tow_t = lab.text(48).strip()
    cr_after = ship(lab)["credit"]
    day_after = lab.z("day") | (lab.z("day", 1) << 8)
    r.append((tow_t == as_seen("CONCORD TOW RESPONDS!")
              and cr_after == cr_before - 50 and day_after == day_before + 5
              and lab.z("shipx") == 7 and lab.z("shipy") == 8 and lab.z("fuel") == 6,
              f"Emergency Tow: \"{tow_t}\", CR {cr_before}->{cr_after}, day {day_before}->{day_after}, H-9 fuel={lab.z('fuel')}"))
    lab.press(fire=True)
    lab.until(lab.chart_ready, 900, "Chart after Tow")

    # 9. Fuel == 0 in portless quadrant I-1 with credit < 50 -> Stranded game over -> report -> Title (hasgame=0)
    st[sh + lab.sym["SH_CREDIT"]] = 20
    st[sh + lab.sym["SH_CREDIT"] + 1] = 0
    lab.poke("shipx", 8)
    lab.poke("shipy", 0)
    lab.poke("curx", 9)
    lab.poke("cury", 0)
    lab.poke("fuel", 0)
    lab.press(fire=True)
    lab.until(lab.scene_ready, 240, "Stranded scene")
    str_t = lab.text(48).strip()
    lab.press(fire=True)
    lab.until(lab.code_ready, 400, "the report")
    lab.press(fire=True)
    lab.until(lab.title_ready, 240, "Title after Stranded")
    r.append((str_t == as_seen("TANKS DRY - NO TOW CR.")
              and lab.z("room") == ROOM_TITLE and lab.z("hasgame") == 0,
              f"Stranded game over: \"{str_t}\" -> report -> Title (hasgame={lab.z('hasgame')})"))
    lab.finish(r)


def test_savekey(r):
    # 1. No SaveKey attached: Title LOAD GAME -> "NO SAVEKEY IN PORT 2"
    lab0 = Rom()
    lab0.until(lab0.title_ready, 200, "title no sk")
    lab0.press("D")  # > LOAD GAME
    lab0.press(fire=True)
    lab0.until(lab0.title_ready, 160, "no savekey message")
    r.append((lab0.text(58).strip() == as_seen("> NO SAVEKEY IN PORT 2"),
              f"Title LOAD without SaveKey: \"{lab0.text(58).strip()}\""))
    lab0.finish(r)

    # 2. Blank SaveKey attached: Title LOAD GAME -> "NO VALID SAVE FOUND"
    sk = SaveKey24LC256()
    lab1 = Rom()
    attach_savekey(lab1, sk)
    lab1.until(lab1.title_ready, 200, "title blank sk")
    lab1.press("D")
    lab1.press(fire=True)
    lab1.until(lab1.title_ready, 300, "blank savekey message")
    r.append((lab1.text(58).strip() == as_seen("> NO VALID SAVE FOUND"),
              f"Title LOAD on blank SaveKey: \"{lab1.text(58).strip()}\""))

    # 3. Full SaveKey round-trip on non-$ACE1 seed $1234!
    # Boot fresh with seed $1234 poked before SET OUT
    lab1.poke("seed", 0x34)
    lab1.poke("seed", 0x12, 1)
    lab1.press("U")  # > SET OUT
    lab1.press(fire=True)
    lab1.until(lab1.chart_ready, 900, "chart seed $1234")

    # Populate rich mid-voyage state
    st = lab1.m.e3ram[lab1.sym["STATE"]]
    b6 = lab1.m.e3ram[lab1.sym["BANK_EXT"]]
    sh = lab1.sym["SHIP"]
    lab1.poke("shipx", 1)
    lab1.poke("shipy", 2)  # B-3
    lab1.poke("fuel", 22)
    lab1.poke("day", 87)
    lab1.poke("day", 0, 1)
    lab1.poke("ovl", 2)
    st[sh + lab1.sym["SH_CREDIT"]] = 4321 & 0xFF
    st[sh + lab1.sym["SH_CREDIT"] + 1] = 4321 >> 8
    for i, v in enumerate((2, 1, 3, 0, 1)):
        st[sh + lab1.sym["SH_GOODS"] + i] = v
    st[sh + lab1.sym["SH_HULL"]] = 16
    for k, v in (("SH_TANK", 1), ("SH_HOLD", 1), ("SH_SHIELD", 2),
                 ("SH_GUN", 1), ("SH_DRIVE", 2), ("SH_SCANNER", 1)):
        st[sh + lab1.sym[k]] = v
    st[sh + lab1.sym["SH_XP"]] = 145
    st[sh + lab1.sym["SH_XP"] + 1] = 0
    st[sh + lab1.sym["SH_REPC"]] = 3
    st[sh + lab1.sym["SH_REPD"]] = 2
    st[sh + lab1.sym["SH_FLAGS"]] = 0x1F
    st[sh + lab1.sym["SH_COIN"]] = 0x3C
    st[sh + lab1.sym["SH_COIN"] + 1] = 0x9A
    put_job(lab1, 0, 3, 12, 110, units=2)
    put_job(lab1, 1, 5, 5, 120, units=1)
    st[lab1.sym["JB_UNITS"]] = 3
    st[lab1.sym["JB_AVAIL"]] = 0x03
    st[lab1.sym["LIT"]] = 0x3F
    st[lab1.sym["CHARTED"] + 0] = 0xA5
    st[lab1.sym["CHARTED"] + 31] = 0x5A
    b6[lab1.sym["DISCOVERED"]:lab1.sym["DISCOVERED"] + 3] = bytes([0x55, 0xAA, 0x0F])
    b6[lab1.sym["EXT_VISITED"]:lab1.sym["EXT_VISITED"] + 3] = bytes([0x12, 0x34, 0x56])

    # Snapshot expected bytes before saving
    want_ship = bytes(st[sh:sh + lab1.sym["SHIP_N"] - 1])  # all except SH_DOCK (forced $FF)
    want_charted = bytes(st[lab1.sym["CHARTED"]:lab1.sym["CHARTED"] + 32])
    want_jobs = bytes(st[lab1.sym["JOBS"]:lab1.sym["JOBS"] + 30])
    want_gal_pm = bytes(lab1.m.e3ram[lab1.sym["BANK_GAL"]][:34])

    # Enter Quadrant -> Bridge -> toggle > SAVE -> Fire!
    lab1.poke("curx", 1)
    lab1.poke("cury", 2)
    lab1.press(fire=True)
    lab1.until(lab1.quad_ready, 300, "quad B-3")
    while lab1.z("qsel") <= lab1.z("qr_n"):
        lab1.press("R")
    lab1.press(fire=True)
    lab1.until(lab1.bridge_ready, 200, "bridge")
    lab1.press("R")  # > SAVE
    lab1.until(lab1.bridge_ready, 120, "bridge save selected")
    lab1.press(fire=True)
    lab1.until(lambda: lab1.z("bsk") == 0 and lab1.bridge_ready(), 240, "savekey write complete")
    saved_msg = lab1.text(72).strip()
    r.append((saved_msg == as_seen("SAVED TO SAVEKEY!") and sk.mem[0x3100:0x3104] == b"LH1!",
              f"Bridge SAVE wrote SaveKey $3100..$317F: \"{saved_msg}\", magic={sk.mem[0x3100:0x3104]!r}"))
    lab1.finish(r)

    # 4. Cold-boot a brand-new Rom() with the SAME SaveKey -> Title -> LOAD GAME!
    lab2 = Rom()
    attach_savekey(lab2, sk)
    lab2.until(lab2.title_ready, 200, "cold boot title")
    lab2.press("D")  # > LOAD GAME
    lab2.press(fire=True)
    lab2.until(lab2.chart_ready, 1200, "chart after SaveKey load")

    st2 = lab2.m.e3ram[lab2.sym["STATE"]]
    b62 = lab2.m.e3ram[lab2.sym["BANK_EXT"]]
    got_seed = lab2.z("seed") | (lab2.z("seed", 1) << 8)
    got_day = lab2.z("day") | (lab2.z("day", 1) << 8)
    got_ship = bytes(st2[sh:sh + lab2.sym["SHIP_N"] - 1])
    got_charted = bytes(st2[lab2.sym["CHARTED"]:lab2.sym["CHARTED"] + 32])
    got_jobs = bytes(st2[lab2.sym["JOBS"]:lab2.sym["JOBS"] + 30])
    got_gal_pm = bytes(lab2.m.e3ram[lab2.sym["BANK_GAL"]][:34])

    ok_zp = (got_seed == 0x1234 and lab2.z("shipx") == 1 and lab2.z("shipy") == 2
             and lab2.z("fuel") == 22 and got_day == 87 and lab2.z("ovl") == 2)
    ok_mem = (got_ship == want_ship and st2[sh + lab2.sym["SH_DOCK"]] == 0xFF
              and got_charted == want_charted and got_jobs == want_jobs
              and st2[lab2.sym["JB_UNITS"]] == 3 and st2[lab2.sym["JB_AVAIL"]] == 0x03
              and st2[lab2.sym["LIT"]] == 0x3F
              and bytes(b62[lab2.sym["DISCOVERED"]:lab2.sym["DISCOVERED"] + 3]) == bytes([0x55, 0xAA, 0x0F])
              and bytes(b62[lab2.sym["EXT_VISITED"]:lab2.sym["EXT_VISITED"] + 3]) == bytes([0x12, 0x34, 0x56]))
    ok_gal = (got_gal_pm == want_gal_pm)
    r.append((ok_zp, f"SaveKey load ZP exact: seed=${got_seed:04X}, pos=({lab2.z('shipx')},{lab2.z('shipy')}), day={got_day}, fuel={lab2.z('fuel')}, ovl={lab2.z('ovl')}"))
    r.append((ok_mem, "SaveKey load restores SHIP, CHARTED, JOBS, LIT, DISCOVERED, EXT_VISITED 100% bit-exact"))
    r.append((ok_gal, "SaveKey load rebuilds multi-seed BANK_GAL for $1234 100% bit-exact"))
    b, at = lab2.m.e3ram[lab2.sym["RAM_LGH"]], lab2.sym
    r.append((b[at["LH_LOADED"]] == 1 and b[at["LH_COUNT"]] == 1 and b[at["LH_DAY0"]] | b[at["LH_DAY0"] + 1] << 8 == got_day
              and b[at["LH_CR"]:at["LH_CR"] + 2] == b[at["LH_CR0"]:at["LH_CR0"] + 2], "and starts the voyage report's ledger from there"))
    lab2.finish(r)


def main():
    r = []
    test_title_and_audio(r)
    test_wild_sites_and_tow(r)
    test_savekey(r)
    report(r)


if __name__ == "__main__":
    main()
