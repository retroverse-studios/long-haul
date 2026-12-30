"""The report of a voyage: its ledger, and the QR code that carries it.

    python3 tests/test_report.py          (make test)

tools/report.py is the reference: Log is the ledger, and pack its link.

1. Hundreds of things happen to a ship (jumps, docking, trades, jobs, finds, a
   raid, goods used up), by chance, and each is told to the cartridge's
   routines (log.inc) and to Log. The accounts and the stops must be the same.
2. The code's page is opened on ledgers like those, short and long, loaded or
   not, and ended each way there is. Its message, and every square on the
   screen, must be the ones tools/send.py makes, and zbarimg reads them, if
   it is here.
3. A voyage by the stick: buy, jump, dock and sell; the report from the bridge,
   and after an ending; the title's VOYAGE REPORT; a new game's empty ledger.
"""
import os
import random
import shutil
import subprocess
import sys
import tempfile

from rig import GAL, GM, ROM_DIR, ROOM_CODE, ROOM_ORBIT, ROOM_QUAD, SEED, Rom, as_seen, call, report
from model import market as M
import test_m5 as T5
import test_port as TP

sys.path.insert(0, os.path.join(ROM_DIR, "tools"))
import report as R                       # noqa: E402
import send                              # noqa: E402

SL_LOG = 28
PI = {R.FUEL: 5, R.REPAIR: 6, R.UPGRADE: 9}
SC = {R.SEALED: 6, R.OPENED: 7, R.STRANDED: 10}
TOOK = {}


class Ship:
    """The ship as the test has it, put into the cartridge before each call."""

    def __init__(self, rng):
        self.pos, self.day, self.credit, self.goods, self.hull = (7, 8), 1, 400, [0] * 5, 20
        self.xp, self.steps, self.beacons, self.charted = rng.choice((0, 77, 300, 511, 700)), rng.randrange(128), rng.randrange(64), 0
        self.up = {k: rng.randrange(1 << n) for k, n in R.UPS}

    def put(self, g):
        st, at = g.m.e3ram[g.sym["STATE"]], g.sym["SHIP"]
        st[at], st[at + 1] = self.credit & 255, self.credit >> 8
        st[at + 2:at + 7] = bytes(self.goods)
        st[at + g.sym["SH_HULL"]] = self.hull
        for k, _ in R.UPS:
            st[at + g.sym["SH_" + k.upper()]] = self.up[k]
        st[at + g.sym["SH_XP"]], st[at + g.sym["SH_XP"] + 1] = self.xp & 255, self.xp >> 8
        st[at + g.sym["SH_FLAGS"]] = self.steps
        st[g.sym["LIT"]] = self.beacons
        g.poke("shipx", self.pos[0])
        g.poke("shipy", self.pos[1])
        g.poke("day", self.day & 255)
        g.poke("day", self.day >> 8, 1)
        self.charted = sum(bin(b).count("1") for b in st[:32])


def tell(g, s, label, a=None):
    s.put(g)
    TOOK[label] = max(TOOK.get(label, 0), call(g, label, SL_LOG, a=a))


def happen(g, s, log, rng):
    """One thing, to the ship, the cartridge and Log."""
    what = rng.choice("jjjjdddbbbsssssfruxo")
    if what == "j":
        s.pos = (rng.randrange(16), rng.randrange(16))
        s.day += rng.randrange(1, 9)
        if not rng.randrange(6):
            s.credit = max(0, min(65000, s.credit + rng.randrange(-300, 500)))
        tell(g, s, "LgArrive")
        log.arrive(s)
    elif what == "d":
        w = rng.randrange(3)
        s.day += 1
        s.credit = min(65000, s.credit + rng.choice((0, 0, 0, rng.randrange(700))))
        tell(g, s, "LgDock", a=w)
        log.dock(s, w)
    elif what in "bs":
        i, room = rng.randrange(5), 30 - sum(s.goods)
        if what == "b" and room > 0 and s.credit > 60:
            n = rng.randrange(1, room + 1)
            each = rng.randrange(5, 200)
            n = min(n, s.credit // each) or 1
            s.credit, s.goods[i] = max(0, s.credit - n * each), s.goods[i] + n
        elif what == "s" and s.goods[i]:
            n = rng.choice((s.goods[i], rng.randrange(1, s.goods[i] + 1)))
            s.credit, s.goods[i] = min(65000, s.credit + n * rng.randrange(5, 260)), s.goods[i] - n
        else:
            return
        g.poke("pn", n)
        tell(g, s, "LgTrade", a=i)
        log.trade(s, i, n)
    elif what in "fru":
        k = {"f": R.FUEL, "r": R.REPAIR, "u": R.UPGRADE}[what]
        s.credit -= rng.randrange(min(s.credit, 900) + 1)
        g.poke("pn", 3)
        tell(g, s, "LgTrade", a=PI[k])
        log.trade(s, k)
    elif what == "x":                               # goods used up, or found
        i = rng.randrange(5)
        s.goods[i] = 0 if rng.randrange(3) else min(30, s.goods[i] + 2)
        tell(g, s, "LgArrive")
        log.arrive(s)
    else:                                           # paid for something, and back in the quadrant
        s.credit = max(0, s.credit - 30)
        tell(g, s, "LgArrive")
        log.arrive(s)


def signed(b):
    return int.from_bytes(b, "little", signed=True)


def ledger(g):
    """The cartridge's, as Log has it."""
    b, stops = g.m.e3ram[g.sym["RAM_LGH"]], g.m.e3ram[g.sym["RAM_LOG"]]
    n, nxt = b[g.sym["LH_N"]], b[g.sym["LH_NEXT"]]
    out = []
    for i in range(n):
        s = stops[((nxt - n + i) % R.RING) * 8:][:8]
        out.append((s[0], (s[1] >> 3 & 3) if s[1] & 0x80 else None, signed(s[2:4]), s[1] & 7 if s[2] | s[3] else None))
    word = lambda k: b[g.sym[k]] | b[g.sym[k] + 1] << 8
    c, t = g.sym["LH_COST"], g.sym["LH_TOT"]
    return dict(count=b[g.sym["LH_COUNT"]], loaded=bool(b[g.sym["LH_LOADED"]]), day0=word("LH_DAY0"), credit0=word("LH_CR0"), credit=word("LH_CR"),
                basis=[b[c + 2 * i] | b[c + 2 * i + 1] << 8 for i in range(5)], total=[signed(b[t + 3 * i:t + 3 * i + 3]) for i in range(11)], stops=out)


def wanted(log):
    return dict(count=log.count, loaded=log.loaded, day0=log.day0 * log.loaded, credit0=log.credit0 * log.loaded, credit=log.credit, basis=log.basis, total=log.total,
                stops=[(t["at"][1] * 16 + t["at"][0], t["world"], t["made"], t["what"] if t["made"] else None) for t in log.stops])


def begin(g, s, loaded, rng):
    """A new ledger, in both."""
    if loaded:
        s.goods = [rng.randrange(5) for _ in range(5)]
        s.day, s.credit, s.pos = rng.randrange(1, 300), rng.randrange(5000), (rng.randrange(16), rng.randrange(16))
        tell(g, s, "LgLoad")
        tell(g, s, "LgGoods")
    else:
        tell(g, s, "LgNew")
        s.xp, s.steps, s.up = 0, 0, dict.fromkeys(s.up, 0)
    return R.Log(SEED, g.m.e3ram[g.sym["RAM_LGH"]][g.sym["LH_NUM"]], s, None if loaded else 0, loaded)


# ---------------------------------------------------------------- the code

GRP0, GRP1 = 0x1B, 0x1C


def shown(g):
    """The squares on the screen: what is sent to the display chip in the code's 90 lines."""
    m, write, lines = g.m, g.m.write, {}

    def spy(addr, v):
        if not addr & 0x1080 and addr & 0x3F in (GRP0, GRP1):
            lines.setdefault(m.clk // 76, []).append((m.clk % 76, addr & 0x3F, v))
        write(addr, v)
    m.write = spy
    g.frame()
    del m.write
    rows = [w for _, w in sorted(lines.items()) if len(w) == 7][:90]       # six strips, and one more to push the last out
    if len(rows) != 90 or len({tuple((c, r) for c, r, _ in w) for w in rows}) != 1 or rows[::2] != rows[1::2]:
        return None
    return [[bool(w[k][2] & 0x80 >> i) for k in range(6) for i in range(8)][send.DOT:send.DOT + send.N] for w in rows[::2]]


def scan(dark):
    n = len(dark) + 8
    with tempfile.TemporaryDirectory() as d:
        p = os.path.join(d, "code.pgm")
        with open(p, "wb") as f:
            f.write(b"P5 %d %d 255\n" % (n * 6, n * 6))
            for y in range(n * 6):
                f.write(bytes(0 if 0 <= y // 6 - 4 < n - 8 and 0 <= x // 6 - 4 < n - 8 and dark[y // 6 - 4][x // 6 - 4]
                              else 255 for x in range(n * 6)))
        return subprocess.run(["zbarimg", "-q", "--raw", p], capture_output=True, text=True).stdout.strip()


def page(g, link):
    """The page is up: is it this link's code? What is wrong, or None."""
    msg = list(g.m.e3ram[g.sym["RAM_QR"]][0x100:0x100 + 156])
    want = send.message(link)
    if msg != want:
        return f"the message differs from byte {next(i for i in range(156) if msg[i] != want[i])}"
    if shown(g) != send.squares(link):
        return "the squares differ"
    if (g.text(66), g.text(73)) != tuple(as_seen(w) for w in send.WORDS):
        return "the words"
    return None


def chance(r):
    bad, codes, longest, links = [], 0, 0, []
    rng = random.Random(5)
    g = Rom()
    g.boot()
    for game, (events, loaded, ending) in enumerate([
            (0, False, R.FLYING), (25, False, R.FLYING), (60, True, R.STRANDED), (90, False, R.SEALED), (140, False, R.OPENED), (900, False, R.DESTROYED),
            (0, True, R.FLYING), (260, True, R.DESTROYED)]):
        s = Ship(rng)
        s.put(g)
        log = begin(g, s, loaded, rng)
        g.poke("hasgame", 1)
        for i in range(events):
            happen(g, s, log, rng)
            if ledger(g) != wanted(log):
                bad.append((game, i))
                break
        s.hull = 0 if ending == R.DESTROYED else 7
        s.put(g)
        if ending in SC:
            g.m.e3ram[g.sym["BANK_EXT"]][g.sym["EXT_SCENE_ID"]] = SC[ending]
        g.poke("hasgame", ending == R.FLYING)
        odd = len(g.bad_frames)
        g.frame()                                   # (the calls were between two frames, so this one is long)
        del g.bad_frames[odd:]
        g.poke("nextroom", ROOM_CODE)
        at = g.n
        g.until(g.code_ready, 900, "the code")
        longest = max(longest, g.n - at)
        g.frame()
        log.close(s)
        link = R.pack(log, s, ending)
        links.append((len(link), R.read(link)["left"], log.count))
        wrong = page(g, link)
        if wrong:
            bad.append((game, wrong))
        elif shutil.which("zbarimg"):
            got = scan(shown(g))
            codes += got == send.SITE + "#" + link
        g.press(fire=True)
        g.until(g.bridge_ready if ending == R.FLYING else g.title_ready, 200, "the way back")
        if ending != R.FLYING:
            row = g.text(42)
            if row != as_seen("  VOYAGE REPORT".ljust(24)):
                bad.append((game, row))
    r.append((not bad, f"8 ledgers and their codes, message and squares {bad[:4]}; letters, left out and stops: {links}"))
    r.append((codes == 8 or not shutil.which("zbarimg"), f"zbarimg reads {codes} of them"))
    r.append((longest < 420, f"a code is whole after {longest} frames at most"))
    r.append((True, "cycles: " + ", ".join(f"{k} {v}" for k, v in TOOK.items())))
    g.finish(r)


# ---------------------------------------------------------------- by the stick

class Seen:
    """What the report has of the model's game."""

    def __init__(self, g):
        self.pos, self.day, self.credit, self.goods, self.hull = g.pos, g.day, g.credit, g.goods, g.hull
        self.xp, self.up, self.charted = g.xp, g.up, len(g.charted)
        self.steps = sum(1 << i for i, f in enumerate(GM.STORY_FLAGS[:7]) if f in g.flags)
        self.beacons = sum(1 << i for i, (c, _, _) in enumerate(GAL.BEACONS) if GAL.parse(c) in g.lit)


def fly(lab, g, p):
    """The cursor to p by the stick, and fire."""
    while lab.z("curx") != p[0]:
        lab.press("R" if lab.z("curx") < p[0] else "L")
    while lab.z("cury") != p[1]:
        lab.press("D" if lab.z("cury") < p[1] else "U")
    lab.press(fire=True)
    g.act(("jump", p))
    lab.until(lambda: lab.quad_ready() and lab.z("phase") == 3, 600, "the jump")


def dock(lab, g, w):
    """From the quadrant, w chosen, to its port."""
    for _ in range(g.quad().worlds.index(w)):
        lab.press("R")
    lab.press(fire=True)
    lab.until(lambda: TP.ready(lab, ROOM_ORBIT), 300, "orbit")
    lab.press(fire=True)
    if g.docked is None:
        g.act(("dock", w))
    p = TP.Port(lab, g, [])
    lab.until(p.ready, 600, "the port")
    return p


def leave(lab, g, p):
    p.go(TP.PI_LEAVE)
    lab.press(fire=True)
    g.act(("leave",))
    lab.until(lambda: TP.ready(lab, ROOM_QUAD), 300, "the quadrant")


def to_report(lab):
    """From the quadrant: the bridge, and its third choice."""
    while lab.z("qsel") <= lab.z("qr_n"):
        lab.press("R")
    lab.press(fire=True)
    lab.until(lab.bridge_ready, 300, "the bridge")
    lab.press("R")
    lab.press("R")
    lab.until(lab.bridge_ready, 100, "REPORT")
    row = lab.text(72)
    lab.press(fire=True)
    lab.until(lab.code_ready, 500, "the code")
    lab.frame()
    return row


def stick(r):
    lab = Rom()
    lab.until(lab.title_ready, 200, "the title")
    r.append((lab.text(42) != as_seen("  VOYAGE REPORT".ljust(24)), "power on: no report on the title"))
    lab.boot()
    g, home = GM.Game(SEED), GAL.written_world(SEED, "TOLLGATE")
    log = R.Log(SEED, lab.m.e3ram[lab.sym["RAM_LGH"]][lab.sym["LH_NUM"]], Seen(g), 0)
    r.append((ledger(lab) == wanted(log), "SET OUT: an empty ledger"))
    # a port in reach that buys medicine, by a jump that meets no raiders
    there = next(w for y in range(16) for x in range(16) if 0 < GAL.dist((x, y), home.pos) <= 4 and (x, y) not in GAL.BLIND
                 for w in GAL.quadrant(SEED, (x, y)).worlds if w.tier in ("sea", "port") and M.trades(w, M.MEDICINE)[1]
                 and not GAL.quadrant(SEED, (x, y)).danger)
    lab.press(fire=True)
    lab.until(lambda: TP.ready(lab, ROOM_QUAD), 300, "H-9")
    p, said = dock(lab, g, home), []

    def same(what, item=None, n=0):
        if item is not None:
            log.trade(Seen(g), item, n)
        if ledger(lab) != wanted(log):
            said.append((what, ledger(lab), wanted(log)))
    log.dock(Seen(g), 0)
    p.go(M.MEDICINE)
    n = g.can_buy(M.MEDICINE)
    p.do()
    g.act(("buy", M.MEDICINE, n))
    same("bought", M.MEDICINE, n)
    leave(lab, g, p)
    log.arrive(Seen(g))
    lab.back()
    fly(lab, g, there.pos)
    log.arrive(Seen(g))
    same("jumped")
    p = dock(lab, g, there)
    log.dock(Seen(g), g.quad().worlds.index(there))
    same("docked")
    p.go(M.MEDICINE)
    lab.press(fire=True)
    lab.until(p.ready, 300, "the amount")
    lab.press("D")                                  # one kept
    lab.until(p.ready, 300, "the amount")
    lab.press(fire=True)
    lab.until(p.ready, 300, "sold")
    g.act(("sell", M.MEDICINE, n - 1))
    same("sold", M.MEDICINE, n - 1)
    p.go(TP.PI_FUEL)
    full = [a for a in g.port_actions() if a[0] == "refuel"]
    if full:
        p.do()
        g.act(full[0])
        same("refuelled", R.FUEL)
    leave(lab, g, p)
    row = to_report(lab)
    log.close(Seen(g))
    link = R.pack(log, Seen(g))
    wrong = page(lab, link)
    r.append((not said and not wrong and row == as_seen("  BACK    SAVE  > REPORT".ljust(24)),
              f"medicine to {there.name}, one kept: the ledger all the way {said[:1]}, and the bridge's code {wrong or 'is its link'}, {link}"))
    got = R.read(link)
    r.append((got["total"][M.MEDICINE] > 0 and got["count"] == 2 and got["stops"][1]["what"] == "medicine" and got["basis"] > 0,
              f"read back: medicine made {got['total'][M.MEDICINE]}, {got['count']} stops, the one kept cost {got['basis']}"))
    lab.press(fire=True)
    lab.until(lab.bridge_ready, 300, "the bridge again")
    r.append((lab.z("hasgame") != 0, "fire: the bridge again, the voyage as it was"))
    lab.finish(r)


def lost(r):
    """Raiders to pay, no credits and the hull nearly gone: the card's way to the report, and the title's."""
    (x, y), day, _ = T5.find_raider_jump(SEED)
    lab = Rom()
    lab.boot()
    for k, v in (("shipx", x - 1), ("shipy", y), ("curx", x), ("cury", y), ("day", day - 1)):
        lab.poke(k, v)
    TP.poke_ship(lab, "credit", 0)
    TP.poke_ship(lab, "credit_hi", 0)
    TP.poke_ship(lab, "hull", 1)
    lab.press(fire=True)
    lab.until(lab.card_ready, 600, "raiders")
    lab.press(fire=True)
    lab.until(lab.card_ready, 300, "the outcome")
    lab.press(fire=True)
    lab.until(lab.code_ready, 500, "the code")
    lab.frame()
    text = bytes(lab.m.e3ram[lab.sym["RAM_QR"]][0x100:0x100 + 156])
    squares = shown(lab)
    lab.press(fire=True)
    lab.until(lab.title_ready, 300, "the title")
    r.append((lab.text(42) == as_seen("  VOYAGE REPORT".ljust(24)) and lab.text(50) == as_seen("> SET OUT".ljust(24)),
              f"the ship lost: the report, and the title: \"{lab.text(42).strip()}\", \"{lab.text(50).strip()}\""))
    lab.press("U")
    lab.until(lab.title_ready, 200, "the row above")
    lab.press(fire=True)
    lab.until(lab.code_ready, 500, "the code again")
    lab.frame()
    r.append((bytes(lab.m.e3ram[lab.sym["RAM_QR"]][0x100:0x100 + 156]) == text and shown(lab) == squares, "from the title, the same code"))
    if shutil.which("zbarimg"):
        got = R.read(scan(squares).split("#")[-1])
        r.append((bool(got) and got["ending"] == "DESTROYED" and got["credit"] == 0, f"it says {got and got['ending']}, day {got and got['day']}"))
    lab.press(fire=True)
    lab.until(lab.title_ready, 300, "the title")
    lab.boot()                                      # SET OUT is the one chosen
    b = ledger(lab)
    r.append((b["count"] == 1 and not any(b["total"]) and b["credit"] == GM.CREDIT_START and not lab.m.e3ram[lab.sym["RAM_LGH"]][lab.sym["LH_END"]],
              "SET OUT again: an empty ledger"))
    lab.finish(r)


def main():
    r = []
    chance(r)
    stick(r)
    lost(r)
    report(r)


if __name__ == "__main__":
    main()
