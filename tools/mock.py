"""Concept mock-ups for a space trader with a sense of travel, at 2600 geometry.

    python3 tools/mock.py mocks/

Not kernel output: what the eye should see on a CRT, drawn on the 2600's grid.
The screen is 160 colour clocks across and 192 lines down. A clock is about
1.6 times as wide as a line is tall, so each clock is drawn 5 px wide and
each line 3 px tall. Text is the lab kit's 3 by 5 font, a dot a clock wide
and two lines tall, four clocks a character. Colours are rough NTSC guesses.

The worlds come from a seed, as Elite's do: a few bytes make the whole map,
so a cartridge can hold a large universe it never stores.
"""
import importlib.util
import math
import os
import random
import sys

from PIL import Image, ImageDraw, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
KIT_FONT = os.path.join(HERE, "..", "..", "atari-lab-kit", "tools", "make_font.py")
spec = importlib.util.spec_from_file_location("kitfont", KIT_FONT)
kitfont = importlib.util.module_from_spec(spec)
spec.loader.exec_module(kitfont)
GLYPH = kitfont.G

SX, SY = 5, 3
W, H = 160, 192

BLACK = (0, 0, 0)
WHITE = (236, 236, 236)
GREY = (110, 110, 110)
DIM = (52, 52, 60)
AMBER = (255, 170, 30)
AMBER_DIM = (120, 72, 10)
AMBER_BG = (22, 12, 0)
CYAN = (90, 200, 220)
GOLD = (236, 200, 80)
RED = (220, 70, 60)
GREEN = (90, 200, 90)
BLUE = (80, 120, 230)
ORANGE = (230, 130, 50)

KINDS = {"FARM": GREEN, "MINE": ORANGE, "YARD": CYAN, "CAPITAL": GOLD, "OUTPOST": GREY,
         "FREE PORT": RED}


# ------------------------------------------------------------------ the worlds
SYL = ["VE", "STA", "KOR", "AN", "NOR", "TI", "LA", "MER", "OS", "UN", "DRA", "SE",
       "RIN", "HA", "BEL", "QU", "ON", "IX", "ZA", "TOR", "AL", "EN", "GOR", "MI"]


def worlds(seed=0x5A4A, n=30):
    """n worlds from a seed: a name of two or three syllables, a place on the
    map, a kind and a tech level. The same seed makes the same universe."""
    r = random.Random(seed)
    out, names = [], set()
    while len(out) < n:
        name = ""
        for _ in range(r.choice((2, 2, 3))):
            sy = r.choice(SYL)
            if len(name) + len(sy) <= 7:
                name += sy
        x, y = r.randrange(14, 146), r.randrange(10, 140)
        if name in names or any(abs(x - w["x"]) * 1.6 + abs(y - w["y"]) < 22 for w in out):
            continue
        names.add(name)
        out.append({"name": name, "x": x, "y": y,
                    "kind": r.choice(list(KINDS)), "tech": r.randrange(1, 9)})
    return out


# ------------------------------------------------------------------ drawing
class Screen:
    def __init__(self, bg=BLACK):
        self.im = Image.new("RGB", (W * SX, H * SY), bg)
        self.d = ImageDraw.Draw(self.im)

    def dot(self, x, y, c, w=1, h=2):
        """w clocks by h lines at clock x, line y."""
        if 0 <= x < W and 0 <= y < H and w > 0 and h > 0:
            self.d.rectangle([x * SX, y * SY, (x + w) * SX - 1, (y + h) * SY - 1], fill=c)

    def text(self, s, col, line, c):
        """Kit text: col in clocks, four a character; each font row two lines."""
        for i, ch in enumerate(s.upper()):
            rows = GLYPH.get(ch, GLYPH[" "])
            for ry, row in enumerate(rows):
                for rx, bit in enumerate(row):
                    if bit == "#":
                        self.dot(col + 4 * i + rx, line + 2 * ry, c)

    def hline(self, x0, x1, y, c, h=1):
        self.dot(x0, y, c, x1 - x0, h)

    def disc(self, cx, cy, r, bands):
        """A planet: a circle r clocks across the middle, a colour per band of
        lines, as a 48-dot sprite with a colour a line would draw it."""
        ry = r * SX / SY
        for y in range(int(cy - ry), int(cy + ry) + 1):
            t = (y - cy) / ry
            if abs(t) > 1:
                continue
            half = r * math.sqrt(1 - t * t)
            c = bands[int((y - (cy - ry)) / (2 * ry) * len(bands)) % len(bands)]
            shade = 0.55 + 0.45 * (1 - abs(t))
            c = tuple(int(v * shade) for v in c)
            self.dot(int(cx - half), y, c, max(1, int(2 * half)), 1)

    def save(self, path):
        self.im.save(path)


def starfield(s, r, n=70, color=DIM):
    for _ in range(n):
        s.dot(r.randrange(W), r.randrange(0, 150), color)


# ------------------------------------------------------------------ 1. the star map
def star_map(ws):
    s = Screen()
    r = random.Random(7)
    starfield(s, r)
    home = ws[3]
    dest = max(ws, key=lambda w: math.hypot(w["x"] - home["x"], (w["y"] - home["y"]) / 1.6))
    # the jump range: a dotted ring round the ship
    rng = 34
    for a in range(0, 360, 9):
        x = home["x"] + rng * math.cos(math.radians(a))
        y = home["y"] + rng * 1.6 * math.sin(math.radians(a))
        s.dot(int(x), int(y), (40, 70, 40), 1, 1)
    # the course: through worlds within range, dotted
    path = [home]
    while path[-1] is not dest:
        here = path[-1]
        near = [w for w in ws if w is not here and math.hypot(w["x"] - here["x"], (w["y"] - here["y"]) / 1.6) <= rng]
        nxt = min(near, key=lambda w: math.hypot(w["x"] - dest["x"], (w["y"] - dest["y"]) / 1.6))
        path.append(nxt)
    for a, b in zip(path, path[1:]):
        steps = int(math.hypot(b["x"] - a["x"], b["y"] - a["y"]) / 3)
        for i in range(1, steps):
            if i % 2:
                s.dot(int(a["x"] + (b["x"] - a["x"]) * i / steps),
                      int(a["y"] + (b["y"] - a["y"]) * i / steps), GOLD, 1, 1)
    for w in ws:
        s.dot(w["x"], w["y"], KINDS[w["kind"]], 2, 4)
    # the cursor on the destination, and the ship's mark
    x, y = dest["x"], dest["y"]
    for dx, dy in ((-3, -4), (4, -4), (-3, 6), (4, 6)):
        s.dot(x + dx, y + dy, WHITE, 1, 2)
    s.dot(home["x"] - 1, home["y"] - 4, WHITE, 4, 1)
    s.text(home["name"], home["x"] + 4, home["y"] - 2, GREY)
    s.text(dest["name"], dest["x"] + 6, dest["y"] - 2, WHITE)
    s.hline(0, W, 158, (30, 30, 40))
    s.text(f"{dest['name']}  {len(path) - 1} JUMPS  FUEL 9/20", 32, 164, WHITE)
    s.text(f"{dest['kind']}  NEWS 7 DAYS OLD", 32, 178, GREY)
    return s, path


# ------------------------------------------------------------------ 2. in transit
def transit(dest):
    s = Screen()
    r = random.Random(3)
    cx, cy = 80, 70
    for _ in range(46):                     # stars streaming out from the middle
        a = r.uniform(0, 2 * math.pi)
        d0 = r.uniform(6, 60)
        ln = d0 * r.uniform(0.25, 0.6)
        c = WHITE if d0 > 40 else GREY
        for k in range(int(ln / 2)):
            d = d0 + 2 * k
            y = int(cy + d * 1.6 * math.sin(a))
            if y < 146:
                s.dot(int(cx + d * math.cos(a)), y, c, 1, 1)
    s.disc(cx, cy, 5, [GREEN, (60, 150, 90), BLUE])
    s.hline(0, W, 150, (30, 30, 40))
    s.text("JUMP 2 OF 3    DAY 19", 32, 155, WHITE)
    s.text(f"{dest['name']} AHEAD  0.4 DAYS", 32, 167, GREY)
    s.text("FIRE: DROP OUT OF WARP", 32, 179, (80, 80, 90))
    return s


# ------------------------------------------------------------------ 3. in orbit
def orbit(dest):
    s = Screen()
    starfield(s, random.Random(11), 50)
    s.disc(112, 76, 38, [(70, 150, 80), (90, 170, 90), (60, 120, 150), (90, 170, 90),
                         (120, 160, 80), (70, 140, 90), (50, 110, 140)])
    s.text(dest["name"], 8, 14, WHITE)
    s.text(dest["kind"], 8, 30, KINDS[dest["kind"]])
    s.text(f"TECH {dest['tech']}", 8, 42, GREY)
    s.text("GRAIN  38", 8, 62, GREY)
    s.text("ORE    71", 8, 74, GREY)
    s.text("PARTS  55", 8, 86, GREY)
    s.text("PIRATES", 8, 106, RED)
    s.text("3 DAYS AGO", 8, 118, RED)
    s.hline(0, W, 150, (30, 30, 40))
    s.text("> DOCK   SCAN   JUMP", 32, 164, WHITE)
    return s


# ------------------------------------------------------------------ 4. the bridge, amber
def console(dest):
    s = Screen(AMBER_BG)
    a, dim = AMBER, AMBER_DIM
    # four panes, 12 characters each, two across and two down
    for x in (8, 80, 152):
        s.dot(x, 14, dim, 1, 170)
    for y in (14, 98, 184):
        s.hline(8, 153, y, dim, 1)
    s.text("STATUS", 12, 18, a)
    s.text("HULL  [[[[[]", 12, 32, a)
    s.text("FUEL  [[[]]]", 12, 44, a)
    s.text("HOLD  14/24", 12, 56, a)
    s.text("CR    1,240", 12, 68, a)
    s.text("DAY   23", 12, 80, a)
    s.text("SECTOR 4.7", 84, 18, a)
    grid = ["  .   .  ", ". O     .", "    @    ", "  .   X  ", " #     . "]
    for i, row in enumerate(grid):
        s.text(row, 86, 32 + 12 * i, a)
    s.text("JOBS", 12, 102, a)
    s.text("ORE>KORR 4D", 12, 116, a)
    s.text("MAIL>ANN 9D", 12, 128, a)
    s.text("--", 12, 140, dim)
    s.text("SHIP", 84, 102, a)
    s.text("HEAD 045", 84, 116, a)
    s.text("WARP 3", 84, 128, a)
    s.text("SHLD 80", 84, 140, a)
    s.text("> PLOT", 84, 160, a)
    s.text("BRIDGE  SELECT: NEXT PANE", 12, 4, dim)
    return s


# ------------------------------------------------------------------ 5. the keypad
def keypad(ws, home):
    s = Screen(AMBER_BG)
    a, dim = AMBER, AMBER_DIM
    s.text("PLOT COURSE", 8, 8, a)
    near = sorted(ws, key=lambda w: math.hypot(w["x"] - home["x"], (w["y"] - home["y"]) / 1.6))[1:8]
    pick = ws.index(near[2]) + 1
    s.text(f"KEY IN A WORLD:  {pick // 10} {pick % 10} _", 8, 24, a)
    for i, w in enumerate(near):
        ly = math.hypot(w["x"] - home["x"], (w["y"] - home["y"]) / 1.6) / 6
        num = ws.index(w) + 1
        s.text(f"{num:02d} {w['name']:<7} {ly:3.0f}LY", 8, 48 + 12 * i, a if num == pick else dim)
    # the 12-key pad, as the controller's overlay would show it
    keys = ["1", "2", "3", "4", "5", "6", "7", "8", "9", "*", "0", "#"]
    for i, k in enumerate(keys):
        x, y = 118 + 12 * (i % 3), 50 + 22 * (i // 3)
        s.dot(x - 2, y - 3, dim, 10, 1)
        s.dot(x - 2, y + 13, dim, 10, 1)
        s.dot(x - 2, y - 3, dim, 1, 17)
        s.dot(x + 8, y - 3, dim, 1, 17)
        s.text(k, x + 2, y + 2, a if k in f"{pick:02d}" else dim)
    s.text("#: GO   *: CLEAR", 8, 150, dim)
    return s


# ------------------------------------------------------------------ the sheet
def sheet(panels, path):
    pw, ph = W * SX, H * SY
    pad, cap = 24, 70
    cols = 2
    rows = (len(panels) + cols - 1) // cols
    im = Image.new("RGB", (cols * pw + (cols + 1) * pad, rows * (ph + cap) + (rows + 1) * pad), (24, 24, 28))
    d = ImageDraw.Draw(im)
    try:
        f1 = ImageFont.truetype("/System/Library/Fonts/Helvetica.ttc", 22)
        f2 = ImageFont.truetype("/System/Library/Fonts/Helvetica.ttc", 16)
    except OSError:
        f1 = f2 = ImageFont.load_default()
    for i, (title, note, scr) in enumerate(panels):
        x = pad + (i % cols) * (pw + pad)
        y = pad + (i // cols) * (ph + cap + pad)
        d.text((x, y), title, fill=(230, 230, 230), font=f1)
        d.text((x, y + 30), note, fill=(160, 160, 165), font=f2)
        im.paste(scr.im, (x, y + cap))
    im.save(path)


def main(out):
    os.makedirs(out, exist_ok=True)
    ws = worlds()
    m, path = star_map(ws)
    dest = path[-1]
    panels = [
        ("1. The star map", "30 worlds from one seed. Dotted ring: jump range. Gold: the course, jump by jump.", m),
        ("2. In transit", "Stars stream past; the next world grows in the middle. A card can stop you.", transit(dest)),
        ("3. In orbit", "The world fills the screen. Prices as heard, and how old the news is.", orbit(dest)),
        ("4. The bridge", "Amber, four panes: status, sector, jobs, ship. SELECT steps the pane.", console(dest)),
        ("5. Plot by keypad", "With the 12-key controller: key in a world's number, # to go.", keypad(ws, path[0])),
    ]
    for i, (_, _, scr) in enumerate(panels):
        scr.save(os.path.join(out, f"{i + 1}.png"))
    sheet(panels, os.path.join(out, "sheet.png"))
    print("worlds:", ", ".join(w["name"] for w in ws))


if __name__ == "__main__":
    main(sys.argv[1] if len(sys.argv) > 1 else "mocks")
