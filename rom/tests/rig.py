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
from model import rng                    # noqa: E402

ROM = os.path.join(ROM_DIR, "build", "longhaul.bin")
SYM = os.path.join(ROM_DIR, "build", "longhaul.sym")
SEED = rng.START                          # tools/galaxy.py deals this seed
ROOM_CHART, ROOM_QUAD = 0, 1
TIER = {"sea": 0, "port": 1, "wild": 2, "edge": 3}
KIND_TEXT = ["FAR", "MIN", "YAR", "CAP", "OUT", "FRE", "WIL", "EDG"]


class Rom(Lab):
    def __init__(self):
        super().__init__(ROM, SYM)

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

    def boot(self):
        self.until(self.chart_ready, 900, "the chart after power on")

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


def line1(q):
    """The quadrant's first line as the model says it: code and names."""
    if q.blind:
        s = "STATIC"
    elif not q.worlds:
        s = GAL.code(*q.pos) + " EMPTY"
    else:
        s = GAL.code(*q.pos) + " " + "".join(w.name + " " for w in q.worlds)
    return (s + " " * 24)[:24]


def line2(q):
    """The second: each world's kind (and tech), the danger, S and N."""
    if q.blind:
        return " " * 24
    s = ""
    for j, w in enumerate(q.worlds):
        if j == 0 and q.written and w.tier in ("wild", "edge"):
            s += KIND_TEXT[6 if w.tier == "wild" else 7] + " "
        elif w.kind is not None:
            s += KIND_TEXT[w.kind] + " " + str(w.tech) + " "
    s += "D" + str(q.danger) + ("S" if q.station else "") + ("N" if q.nebula else "")
    return (s + " " * 24)[:24]


def _glyph(rows):
    return tuple(sum(1 << (2 - i) for i, ch in enumerate(r) if ch == "#") for r in rows)


_KEY = {_glyph(rows): c for c, rows in FONT.items()}


def as_seen(s):
    """A string as the screen can show it: characters the font draws alike
    read back as one of them (labtest.text's choice)."""
    return "".join(_KEY.get(_glyph(FONT[c]), "?") if c in FONT else "?" for c in s)


def call(lab, label, slice_, most=200000):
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
    m.pc = lab.sym[label]
    start = m.clk
    for _ in range(most):
        m.step()
        if m.pc == ret and m.sp == sp:
            break
    else:
        raise AssertionError(f"{label} did not return")
    took = m.clk - start
    m.pc, m.sp, m.e3slice, m.e3bank, m.a, m.x, m.y = keep
    return took
