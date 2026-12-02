"""Walk the ROM through the galaxy and check it against tools/galaxy.py.

    python3 tools/walk_test.py

Jumps right, down, left, up, then three more ways, in the lab kit's
emulator. After each arrival, the ROM's register must be the model's state
for the quadrant it says it is in, and the jump back must undo the jump
there. Every frame must be 262 lines.
"""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "..", "..", "kit", "tools"))
sys.path.insert(0, HERE)
import vcs           # noqa: E402
import galaxy as G   # noqa: E402

BUILD = os.path.join(HERE, "..", "build")
MOVES = ["R", "D", "L", "U", "D", "D", "R"]


def main():
    sym = vcs.symbols(os.path.join(BUILD, "galaxy.sym"))
    run = vcs.Run(open(os.path.join(BUILD, "galaxy.bin"), "rb").read(), sym)
    z = lambda n, i=0: run.m.ram[(sym[n] & 0x7F) + i]
    bad, frames, f = [], 0, 0

    def frame(stick="", fire=False):
        nonlocal frames
        n = run.frame(stick=stick, fire=fire)
        frames += 1
        if n != 262:
            bad.append(f"frame {frames}: {n} lines")

    def press(stick="", fire=False):
        for _ in range(4):
            frame(stick, fire)
        for _ in range(4):
            frame()

    def check(what):
        q = z("qy") * 16 + z("qx")
        reg = z("reg") | z("reg", 1) << 8
        want = G.state(q)
        ok = reg == want
        print(f"  {'ok  ' if ok else 'FAIL'}  {what}: at {G.code(z('qx'), z('qy'))}, register ${reg:04X}"
              f" (model ${want:04X})")
        return ok

    for _ in range(20):
        frame()
    good = check("the start")
    for m in MOVES:
        press(m)
        press(fire=True)
        for _ in range(400):
            frame()
            if z("phase") == 0 and z("ptime") > 2:
                break
        good &= check(f"after a jump {m}")
    good &= not bad
    print(f"  {'ok  ' if not bad else 'FAIL'}  {frames} frames, "
          + ("all 262 lines" if not bad else "; ".join(bad[:5])))
    print("ALL PASS" if good else "SOMETHING FAILED")
    return 0 if good else 1


if __name__ == "__main__":
    sys.exit(main())
