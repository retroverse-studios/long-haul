"""The second sheet of mock-ups: the jump, a sector from one byte, the bar,
a dogfight and the ship's log.

    python3 tools/mock2.py mocks/

The galaxy is 16 by 16 quadrants, each named by a code (F-11). Pitfall!'s
trick makes each one: an 8-bit shift register, stepped once a quadrant from
the game's seed, gives a byte, and the byte's bits say what is there. The
register runs backwards as easily as forwards, so nothing is stored and
every quadrant is the same each time you come back.
"""
import math
import os
import random
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from mock import (Screen, sheet, starfield, W, H, BLACK, WHITE, GREY, DIM,  # noqa: E402
                  AMBER, AMBER_DIM, AMBER_BG, CYAN, GOLD, RED, GREEN, BLUE, ORANGE)


# ------------------------------------------------------------------ the register
def step(b):
    """One step of an 8-bit Galois shift register (taps $B8): 255 states."""
    return (b >> 1) ^ (0xB8 if b & 1 else 0)


def back(b):
    """The step undone: Pitfall! walks left this way."""
    top = b & 0x80
    b = (b ^ 0xB8) if top else b
    return ((b << 1) | (1 if top else 0)) & 0xFF


def quadrant_byte(seed, qx, qy):
    b = seed or 1
    for _ in range(qy * 16 + qx + 1):
        b = step(b)
    return b


STARS = [("WHITE STAR", WHITE), ("YELLOW STAR", GOLD), ("RED DWARF", RED), ("BLUE GIANT", BLUE)]


def decode(b):
    """What a quadrant's byte says: bits 0-1 the star, 2-3 how many worlds,
    4 a station, 5 a nebula, 6-7 how dangerous (pirates)."""
    return {"star": STARS[b & 3], "worlds": (b >> 2) & 3, "station": b >> 4 & 1,
            "nebula": b >> 5 & 1, "danger": b >> 6}


def code(qx, qy):
    return f"{'ABCDEFGHIJKLMNOP'[qx]}-{qy + 1}"


# ------------------------------------------------------------------ 6. the jump
def jump(qx, qy):
    """Three moments in one picture, top to bottom: the code keyed in, the
    tunnel, the arrival flash."""
    s = Screen()
    # the code
    s.text("JUMP TO QUADRANT", 32, 6, AMBER)
    s.text(f"   {code(qx, qy)}    FUEL -3", 32, 18, WHITE)
    s.hline(0, W, 32, (30, 30, 40))
    # the tunnel: rings closing on the middle, a colour each
    cx, cy = 80, 78
    for i, c in enumerate([(40, 40, 120), (60, 60, 170), (90, 90, 210), (140, 140, 240), WHITE]):
        r = 44 - 9 * i
        for a in range(0, 360, 6 + i):
            x = cx + r * math.cos(math.radians(a + 7 * i))
            y = cy + r * 0.85 * math.sin(math.radians(a + 7 * i))
            s.dot(int(x), int(y), c, 2 if i < 3 else 1, 1)
    s.hline(0, W, 124, (30, 30, 40))
    # the arrival: a flash, then the star
    for y in range(128, 152):
        k = 1 - abs(y - 140) / 12
        c = tuple(int(255 * k) for _ in range(3))
        s.hline(int(80 - 70 * k), int(80 + 70 * k), y, c, 1)
    s.text(f"QUADRANT {code(qx, qy)}", 32, 160, WHITE)
    s.text("ARRIVED  DAY 31", 32, 174, GREY)
    return s


# ------------------------------------------------------------------ 7. a quadrant
def quadrant(seed, qx, qy):
    b = quadrant_byte(seed, qx, qy)
    q = decode(b)
    s = Screen()
    r = random.Random(b)
    if q["nebula"]:
        for _ in range(260):
            x, y = r.randrange(0, 160), r.randrange(10, 140)
            if (x - 50) ** 2 / 2500 + (y - 60) ** 2 / 4000 < 1:
                s.dot(x, y, (60, 20, 70), 2, 2)
    starfield(s, r, 40)
    name, col = q["star"]
    s.disc(80, 72, 9 if name != "RED DWARF" else 6, [col])
    for i in range(q["worlds"] or 1):
        if not q["worlds"]:
            break
        a = r.uniform(0, 2 * math.pi)
        rr = 18 + 10 * i
        s.disc(int(80 + rr * math.cos(a)), int(72 + rr * 1.3 * math.sin(a)), 3,
               [[GREEN, ORANGE, CYAN][i % 3]])
    if q["station"]:
        s.dot(128, 40, WHITE, 4, 6)
        s.dot(126, 42, GREY, 8, 2)
    for i in range(q["danger"]):
        s.text("X", 20 + 10 * i, 120, RED)
    s.hline(0, W, 150, (30, 30, 40))
    s.text(f"QUADRANT {code(qx, qy)}  BYTE {b:08b}", 8, 155, WHITE)
    s.text(f"{name}  {q['worlds']} WORLDS", 8, 167, GREY)
    s.text(f"{'STATION' if q['station'] else 'NO STATION'}  PIRATES {'-' * 0}{q['danger']}", 8, 179, GREY)
    return s


# ------------------------------------------------------------------ 8. the bar
def figure(s, x, y, body, head=(220, 180, 150)):
    """A person as a 2600 sprite: 8 dots across, a colour a line."""
    rows = ["..####..", "..####..", "...##...", ".######.", "########", "##.##.##",
            "##.##.##", "..####..", "..#..#..", "..#..#.."]
    for i, row in enumerate(rows):
        for j, ch in enumerate(row):
            if ch == "#":
                s.dot(x + j, y + 4 * i, head if i < 3 else body, 1, 4)


def bar():
    s = Screen((14, 8, 20))
    for y in range(0, 60, 2):                 # the back wall, darker toward the top
        s.hline(0, W, y, (24 + y // 3, 14, 30 + y // 4), 2)
    s.text("BAR", 20, 14, (255, 80, 160))     # the sign, which blinks
    s.dot(17, 10, (255, 80, 160), 16, 1)
    s.dot(17, 26, (255, 80, 160), 16, 1)
    for i in range(6):                         # bottles on a shelf
        s.dot(96 + 8 * i, 30, [GREEN, GOLD, CYAN, RED, GREEN, BLUE][i], 2, 10)
    s.hline(88, 150, 40, (90, 60, 40), 2)
    figure(s, 110, 52, (120, 120, 140))       # the barkeep
    s.hline(0, W, 96, (110, 70, 40), 6)       # the counter
    s.hline(0, W, 102, (70, 40, 25), 30)
    figure(s, 30, 58, (60, 110, 160))         # a pilot on a stool
    s.dot(38, 98, GREY, 1, 30)
    s.hline(34, 44, 128, GREY, 1)
    s.text("A PILOT WANTS A CRATE", 8, 140, WHITE)
    s.text("TAKEN TO F-11. 400 CR.", 8, 152, WHITE)
    s.text("< TAKE IT    > NOT NOW", 8, 170, AMBER)
    return s


# ------------------------------------------------------------------ 9. a dogfight
def dogfight():
    s = Screen()
    starfield(s, random.Random(5), 60)
    # an enemy: an 8-dot sprite, with its twin a little behind
    ship = ["...##...", "..####..", "#.####.#", "########", "#.#..#.#", "#......#"]
    for (ex, ey, c) in ((96, 50, RED), (40, 30, (150, 50, 50))):
        for i, row in enumerate(ship):
            for j, ch in enumerate(row):
                if ch == "#":
                    s.dot(ex + j, ey + 3 * i, c, 1, 3)
    # the crosshair and two shots meeting at it
    cx, cy = 80, 66
    for d in (4, 5, 6):
        for dx, dy in ((d, 0), (-d, 0), (0, d * 2), (0, -d * 2)):
            s.dot(cx + dx, cy + dy, GREEN, 1, 1)
    for k in range(10):
        s.dot(30 + 5 * k, 140 - 7 * k, CYAN, 1, 2)
        s.dot(130 - 5 * k, 140 - 7 * k, CYAN, 1, 2)
    # the cockpit frame as playfield
    for y in range(124, 192):
        w = (y - 124) // 3
        s.dot(0, y, (40, 40, 60), 20 + w, 1)
        s.dot(140 - w, y, (40, 40, 60), 20 + w, 1)
    s.hline(0, W, 150, (40, 40, 60), 42)
    s.text("SHIELD [[[[]]   RAIDERS 2", 16, 158, GREEN)
    s.text("PULL BACK: RUN FOR IT", 16, 174, GREY)
    return s


# ------------------------------------------------------------------ 10. the ship's log
def log_screen():
    s = Screen(AMBER_BG)
    s.text("SHIP'S LOG", 8, 10, AMBER)
    s.text("WRITE THIS DOWN:", 8, 30, AMBER_DIM)
    for i, grp in enumerate(["K7QMZ", "3XHAP", "N4RTW", "B8CJE"]):
        s.text(grp, 8 + 24 * i, 48, AMBER)
    s.text("IT KEEPS:", 8, 76, AMBER_DIM)
    for i, t in enumerate(["THE GALAXY'S SEED", "WHERE YOU ARE: F-11",
                           "SHIP, CARGO, CREDITS", "QUESTS DONE: 3 OF 12", "WHO OWES YOU"]):
        s.text(t, 12, 90 + 12 * i, AMBER)
    s.text("FIRE: BACK TO THE BRIDGE", 8, 172, AMBER_DIM)
    return s


def main(out):
    os.makedirs(out, exist_ok=True)
    seed = 0x5A
    panels = [
        ("6. The jump", "Key in a quadrant code; the tunnel; the arrival flash. One picture, three moments.", jump(5, 10)),
        ("7. A quadrant from one byte", "Pitfall!'s trick: the byte's bits give the star, the worlds, a station, pirates.", quadrant(seed, 5, 10)),
        ("8. The bar", "A still picture, the sign blinking. Quests come from the people in it.", bar()),
        ("9. A dogfight", "Short and optional: two raiders, a crosshair, run or fight.", dogfight()),
        ("10. The ship's log", "The password: 20 letters keep the seed, the ship and the quests.", log_screen()),
    ]
    for i, (_, _, scr) in enumerate(panels):
        scr.save(os.path.join(out, f"{i + 6}.png"))
    sheet(panels, os.path.join(out, "sheet2.png"))
    for q in ((0, 0), (5, 10), (15, 15)):
        b = quadrant_byte(seed, *q)
        assert back(step(b)) == b
        print(code(*q), f"{b:08b}", decode(b))


if __name__ == "__main__":
    main(sys.argv[1] if len(sys.argv) > 1 else "mocks")
