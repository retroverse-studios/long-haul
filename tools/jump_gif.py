"""The jump, animated: python3 tools/jump_gif.py mocks/jump.gif

About four seconds at 20 frames a second (the 2600 runs at 60; each GIF
frame stands for three). Every effect is one the 2600 does cheaply: dots
that move (missiles and the ball), rings whose colours cycle (a colour a
line), a flash (the background colour), a disc that grows (a sprite
stretched a line at a time).
"""
import math
import os
import random
import sys

from PIL import Image

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from mock import Screen, W, H, WHITE, GREY, AMBER, GOLD, GREEN, ORANGE, CYAN  # noqa: E402
from mock2 import quadrant_byte, decode, code  # noqa: E402

CX, CY = 80, 72
SEED = 0x5A
FROM, TO = (2, 3), (5, 10)


def stars(n=60, seed=1):
    r = random.Random(seed)
    return [(r.uniform(0, 2 * math.pi), r.uniform(4, 90)) for _ in range(n)]


def hud(s, a, b, ca=WHITE, cb=GREY):
    s.hline(0, W, 150, (30, 30, 40))
    s.text(a, 32, 158, ca)
    s.text(b, 32, 172, cb)


def static_field(s, field):
    for ang, d in field:
        x, y = CX + d * math.cos(ang), CY + d * 1.6 * math.sin(ang)
        if y < 146:
            s.dot(int(x), int(y), GREY, 1, 1)


def quadrant_scene(s, q, grow=1.0, worlds=3):
    name, col = q["star"]
    r = max(1, int(9 * grow))
    s.disc(CX, CY, r, [col])
    rr = random.Random(7)
    for i in range(min(q["worlds"], worlds)):
        ang = rr.uniform(0, 2 * math.pi)
        d = 18 + 10 * i
        s.disc(int(CX + d * math.cos(ang)), int(CY + d * 1.3 * math.sin(ang)), 3, [[GREEN, ORANGE, CYAN][i % 3]])


def frames():
    out = []
    field = stars()
    here = decode(quadrant_byte(SEED, *FROM))
    there = decode(quadrant_byte(SEED, *TO))
    target = code(*TO)
    typed = f"JUMP TO {target}"
    # 1. the code keyed in, over the quadrant we are in
    for t in range(16):
        s = Screen()
        static_field(s, field)
        quadrant_scene(s, here)
        n = min(len(typed), 8 + t // 2)
        hud(s, typed[:n] + ("_" if t % 4 < 2 else " "), f"QUADRANT {code(*FROM)}", AMBER)
        out.append(s)
    # 2. the stars stream out, faster and longer
    for t in range(22):
        s = Screen()
        k = t / 21
        for ang, d in field:
            d2 = (d + 140 * k * k * (d / 90 + 0.3)) % 95 + 3
            ln = 1 + int(20 * k * (d2 / 95))
            for j in range(0, ln, 2):
                dd = d2 + j
                x, y = CX + dd * math.cos(ang), CY + dd * 1.6 * math.sin(ang)
                if y < 146:
                    s.dot(int(x), int(y), WHITE if dd > 40 else GREY, 1, 1)
        if t < 8:
            quadrant_scene(s, here, grow=1 - t / 8)
        hud(s, "ENGAGING", "FUEL -3")
        out.append(s)
    # 3. the tunnel: rings move outward, colours cycling a line at a time
    for t in range(22):
        s = Screen()
        for i in range(7):
            r = ((i * 9 + t * 3) % 63) + 2
            hue = (t * 2 + i * 3) % 16
            c = [(60, 60, 200), (90, 60, 220), (140, 70, 220), (200, 90, 200), (230, 120, 160),
                 (240, 160, 120), (240, 210, 110), (200, 230, 120)][hue % 8]
            for a in range(0, 360, max(3, 14 - r // 6)):
                x = CX + r * math.cos(math.radians(a))
                y = CY + r * 0.95 * math.sin(math.radians(a))
                if y < 146:
                    s.dot(int(x), int(y), c, 2 if r > 30 else 1, 2 if r > 30 else 1)
        hud(s, "IN THE JUMP", f"{target}  {int(100 * t / 21):3d}%")
        out.append(s)
    # 4. the flash
    for t in range(6):
        v = int(255 * (1 - t / 6))
        s = Screen((v, v, v))
        out.append(s)
    # 5. the new quadrant: the star grows, the worlds come in one by one
    for t in range(26):
        s = Screen()
        static_field(s, stars(60, seed=9))
        g = min(1.0, t / 10)
        quadrant_scene(s, there, grow=g, worlds=max(0, (t - 8) // 4))
        hud(s, f"QUADRANT {target}", f"{there['star'][0]}  {there['worlds']} WORLDS" if t > 10 else "ARRIVED")
        out.append(s)
    # and hold
    out += [out[-1]] * 14
    return out


def main(path):
    ims = [f.im.resize((W * 4, H * 2 + H // 2), Image.NEAREST) for f in frames()]
    ims[0].save(path, save_all=True, append_images=ims[1:], duration=50, loop=0, optimize=True)
    print(path, len(ims), "frames")


if __name__ == "__main__":
    main(sys.argv[1] if len(sys.argv) > 1 else "mocks/jump.gif")
