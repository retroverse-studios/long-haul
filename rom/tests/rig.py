"""What the ROM's tests share: the cartridge in the kit's 6507 (labtest.py),
the model beside it, and the record and the text the model says a quadrant
should show.

The tests drive the ROM as a player would (the stick, fire, SELECT). To
look at a quadrant the ship cannot reach in one game, they put the ship
there by writing its position into zero page, then fire on it: the ROM
still walks its register there and decodes it itself.
"""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROM_DIR = os.path.join(HERE, "..")
ROOT = os.path.join(ROM_DIR, "..")
sys.path.insert(0, os.path.join(ROOT, "kit", "tools"))
sys.path.insert(0, ROOT)

from labtest import Lab, report          # noqa: E402,F401
from make_font import G as FONT          # noqa: E402
from model import galaxy as GAL          # noqa: E402
from model import game as GM             # noqa: E402
from model import rng                    # noqa: E402

ROM = os.path.join(ROM_DIR, "build", "longhaul.bin")
SYM = os.path.join(ROM_DIR, "build", "longhaul.sym")
SEED = rng.START                          # tools/galaxy.py deals this seed
ROOM_CHART, ROOM_QUAD, ROOM_ORBIT, ROOM_PORT, ROOM_TITLE, ROOM_BRIDGE, ROOM_CARD, ROOM_SCENE = 0, 1, 2, 3, 4, 5, 6, 7
ROOM_CODE = 10
TIER = {"sea": 0, "port": 1, "wild": 2, "edge": 3}
KIND_TEXT = ["FAR", "MIN", "YAR", "CAP", "OUT", "FRE", "WIL", "EDG"]


class Rom(Lab):
    def __init__(self):
        super().__init__(ROM, SYM)

    ROOM_ENDS = ("CHARTZP_END", "QUADZP_END", "ORBITZP_END", "PORTZP_END", "TITLEZP_END", "BRIDGEZP_END", "CARDZP_END", "SCENEZP_END",
                 "RINGSZP_END", "HOWZP_END", "CODEZP_END")

    def frame(self, *a, **k):
        """A frame, and how deep the stack went in it, for the room it was in:
        each room's variables end at their own place, the stack must not
        reach them (the kit's check takes the lowest of all)."""
        room = self.z("room")
        self.m.sp_low = 0xFF
        got = super().frame(*a, **k)
        end = max(self.sym[self.ROOM_ENDS[r]] for r in {room, self.z("room")} if r < len(self.ROOM_ENDS))
        if self.m.sp_low + 1 < end and not getattr(self, "stack_bad", None):
            self.stack_bad = (self.n, room, self.m.sp_low + 1, end)
        self.deepest = min(getattr(self, "deepest", 0x100), self.m.sp_low + 1)
        return got

    def finish(self, results):
        super().finish(results)
        bad = getattr(self, "stack_bad", None)
        results[-1] = (bad is None, f"the stack's lowest byte ${self.deepest:02X}, never into the room's variables"
                       + ("" if bad is None else f"; NOT frame {bad[0]}, room {bad[1]}: ${bad[2]:02X}, below ${bad[3]:02X}"))

    def poke(self, name, v, i=0):
        self.m.ram[((self.sym[name] & 0x7F) + i) & 0x7F] = v & 0xFF

    def reg(self):
        return self.z("reg") | self.z("reg", 1) << 8

    def until(self, cond, most, what):
        for _ in range(most):
            if cond():
                return True
            self.frame()
        raise AssertionError(f"frame {self.n}: still waiting for {what} after {most} frames")

    def chart_ready(self):
        """On the chart, dealt, its kernel in RAM, the scan and the text done."""
        return (self.z("room") == ROOM_CHART and self.z("clearing") == 0
                and self.z("newgame") == 0 and self.z("ckstep") == self.sym["CK_READY"]
                and self.z("scan") == 0 and self.z("ldirty") == 0)

    def quad_ready(self):
        """In the quadrant, decoded, its two lines drawn."""
        return (self.z("room") == ROOM_QUAD and self.z("clearing") == 0
                and self.z("qstep") == 0 and self.z("qldirty") == 0)

    def title_ready(self):
        """On the illustrated title or options screen, banner/clear and all rows drawn."""
        want = self.sym["TITLE_STEPS_O"] if self.z("tmode") else self.sym["TITLE_STEPS_T"]
        return (self.z("room") == ROOM_TITLE and self.z("clearing") == 0
                and self.z("tpic") == 24 and self.z("tsk") == 0
                and self.z("tstep") == want)

    def bridge_ready(self):
        """On the bridge screen, all 10 rows drawn."""
        return (self.z("room") == ROOM_BRIDGE and self.z("clearing") == 0
                and self.z("bstep") == self.sym["BRIDGE_STEPS"])

    def card_ready(self):
        """On the card screen, 96x48 picture and all 4 text rows drawn."""
        return (self.z("room") == ROOM_CARD and self.z("clearing") == 0
                and self.z("cpic") == 12 and self.z("cstep") == self.sym["CARD_STEPS"])

    def scene_ready(self):
        """On the cut scene theater, 96x48 picture and all 4 text rows drawn."""
        return (self.z("room") == ROOM_SCENE and self.z("clearing") == 0
                and self.z("spic") == 12 and self.z("sstep") == self.sym["SCENE_STEPS"])

    def code_ready(self):
        """On the report's page, its code all there."""
        return (self.z("room") == ROOM_CODE and self.z("clearing") == 0
                and self.z("QST") == self.sym["QS_DONE"])

    def boot(self):
        self.until(self.title_ready, 200, "the title after power on")
        self.press(fire=True)
        self.until(self.chart_ready, 900, "the chart after SET OUT")

    def look(self, x, y):
        """From the chart: the ship to (x, y), and fire on it."""
        self.until(self.chart_ready, 600, "the chart")
        for n in ("shipx", "curx"):
            self.poke(n, x)
        for n in ("shipy", "cury"):
            self.poke(n, y)
        self.press(fire=True)
        self.until(self.quad_ready, 300, f"the quadrant {GAL.code(x, y)}")

    def back(self):
        """From the quadrant: the stick to CHART, and fire."""
        while self.z("qsel") < self.z("qr_n"):
            self.press("R")
        self.press(fire=True)
        self.until(self.chart_ready, 900, "the chart again")

    def record(self):
        return {
            "star": self.z("qr_star"), "danger": self.z("qr_danger"),
            "flags": self.z("qr_flags"), "n": self.z("qr_n"), "wi": self.z("qr_wi"),
            "kt": [self.z("qr_kt", i) for i in range(3)],
            "syl": [self.z("qr_syl", i) for i in range(6)],
        }

    def text(self, row):
        return super().text(row, FONT)


def rom_names(r):
    """The worlds' names the record holds, as the ROM would write them."""
    out = []
    for j in range(r["n"]):
        if j == 0 and r["flags"] & 8:
            out.append(GAL.WRITTEN[r["wi"]][1])
            continue
        b0, b1 = r["syl"][2 * j], r["syl"][2 * j + 1]
        name = GAL.SYL[b0 & 31] + GAL.SYL[b1 & 31]
        if b0 & 0x20:
            name += GAL.SYL[(b1 >> 5) & 3]
        out.append(name)
    return out


def compare(r, q):
    """The record against the model's quadrant: a list of what differs."""
    bad = []

    def want(what, got, model):
        if got != model:
            bad.append(f"{what}: ROM {got!r}, model {model!r}")

    f = r["flags"]
    want("star", r["star"], q.star)
    want("danger", r["danger"], q.danger)
    want("station", bool(f & 1), q.station)
    want("nebula", bool(f & 2), q.nebula)
    want("blind", bool(f & 4), q.blind)
    want("written", bool(f & 8), q.written is not None)
    if q.written:
        want("tier", (f >> 4) & 3, TIER[q.written[2]])
        want("written world", GAL.WRITTEN[r["wi"]][1], q.written[1])
    want("worlds", r["n"], len(q.worlds))
    for j, w in enumerate(q.worlds[:r["n"]]):
        kt = r["kt"][j]
        want(f"world {j} kind", kt & 7, 0 if w.kind is None else w.kind + 1)
        if w.tier in ("sea", "port"):
            want(f"world {j} tech", ((kt >> 3) & 7) + 1, w.tech)
    want("names", rom_names(r), [w.name for w in q.worlds])
    return bad


def paged(head, chunks):
    """A line as the ROM pages it (text.inc, "Pages"): head, then each chunk
    after its separator; a chunk that would cross column 24 starts the
    second page instead, its separator dropped. The pages, 24 letters each:
    one, or two if the line runs past 24."""
    s = head
    for sep, chunk in chunks:
        t = s + sep + chunk
        s = s.ljust(24) + chunk if len(s) <= 24 < len(t) else t
    return [s[:24].ljust(24)] + ([s[24:48].ljust(24)] if len(s) > 24 else [])


def line1(q):
    """The quadrant's first line as the model says it, its pages: the code
    and the names."""
    if q.blind:
        return paged("STATIC", [])
    if not q.worlds:
        return paged(GAL.code(*q.pos) + " EMPTY", [])
    return paged(GAL.code(*q.pos), [(" ", w.name) for w in q.worlds])


def shows(got, pages):
    """The line on the screen is one of its pages."""
    return got in [as_seen(p) for p in pages]


def kind_text(q, j):
    w = q.worlds[j]
    if j == 0 and q.written and w.tier in ("wild", "edge"):
        return KIND_TEXT[6 if w.tier == "wild" else 7]
    if w.kind is None:
        return "ROCK"
    return KIND_TEXT[w.kind] + " " + str(w.tech)


def line2(q, sel=0):
    """The second, its pages: the world chosen (sel) and its kind and tech,
    then the danger, S and N; or CHART, and the danger in words if any."""
    if q.blind:
        return paged("", [])
    tail = "D" + str(q.danger) + ("S" if q.station else "") + ("N" if q.nebula else "")
    if sel < len(q.worlds):
        return paged("> " + q.worlds[sel].name, [(" ", kind_text(q, sel) + " " + tail)])
    return paged("> CHART" + (f" DANGER {q.danger}" if q.danger else ""), [])


def _glyph(rows):
    return tuple(sum(1 << (2 - i) for i, ch in enumerate(r) if ch == "#") for r in rows)


_KEY = {_glyph(rows): c for c, rows in FONT.items()}


def as_seen(s):
    """A string as the screen can show it: characters the font draws alike
    read back as one of them (labtest.text's choice)."""
    return "".join(_KEY.get(_glyph(FONT[c]), "?") if c in FONT else "?" for c in s)


def call(lab, label, slice_, most=200000, a=None, x=None):
    """Run the routine `label` in ROM slice `slice_` straight from the test,
    as a FarCall would, and come back: the cycles it took. The frame it
    interrupts is not run on, so call it between frames."""
    m = lab.m
    keep = (m.pc, m.sp, m.e3slice, m.e3bank, m.a, m.x, m.y)
    ret = 0xFFF0                         # never reached by the routine itself
    m.push((ret - 1) >> 8)
    m.push((ret - 1) & 0xFF)
    sp = m.sp + 2
    m.e3slice, m.e3bank = slice_, None
    cur = lab.z("curslice")              # as FarCall leaves it: the fixed slice's
    lab.poke("curslice", slice_)         # helpers come back to this slice
    m.pc = lab.sym[label]
    if a is not None:
        m.a = a
    if x is not None:
        m.x = x
    start = m.clk
    for _ in range(most):
        m.step()
        if m.pc == ret and m.sp == sp:
            break
    else:
        raise AssertionError(f"{label} did not return")
    took = m.clk - start
    lab.poke("curslice", cur)
    lab.regs = (m.a, m.x, m.y)           # what it left in the registers
    m.pc, m.sp, m.e3slice, m.e3bank, m.a, m.x, m.y = keep
    return took


SHIP_FIELDS = ["credit", "credit_hi", "g0", "g1", "g2", "g3", "g4", "hull", "tank", "hold",
               "shield", "gun", "drive", "scanner", "xp", "xp_hi", "rep_c", "rep_d",
               "f0", "f1", "f2", "coin", "coin_hi", "dock"]


def ship(lab):
    """The ship's block in RAM bank 3, by field, words joined."""
    st = lab.m.e3ram[lab.sym["STATE"]]
    b = st[lab.sym["SHIP"]:lab.sym["SHIP"] + lab.sym["SHIP_N"]]
    v = dict(zip(SHIP_FIELDS, b))
    for k in ("credit", "xp", "coin"):
        v[k] |= v.pop(k + "_hi") << 8
    v["goods"] = [v.pop(f"g{i}") for i in range(5)]
    v["flags"] = v.pop("f0") | v.pop("f1") << 8 | v.pop("f2") << 16
    return v


def ship_of(g, dock):
    """The same fields from the model's game."""
    return {"credit": g.credit, "goods": list(g.goods), "hull": g.hull,
            **{k: g.up[k] for k in ("tank", "hold", "shield", "gun", "drive", "scanner")},
            "xp": g.xp, "rep_c": g.rep["concord"], "rep_d": g.rep["drift"],
            "flags": sum(1 << i for i, f in enumerate(GM.STORY_FLAGS) if f in g.flags),
            "coin": g.coin.s, "dock": dock}
