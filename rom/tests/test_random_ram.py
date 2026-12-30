"""Power on with rubbish in the cartridge's RAM, as a real one has.

    python3 tests/test_random_ram.py          (make test)

A cartridge's RAM holds whatever it likes at power on; an emulator may clear
it, which hides a room that reads its RAM before writing it. So the RAM is
filled at random, a game is dealt, and every frame must still be 262 lines.
Then the wait after SET OUT: what the screen says, how long it lasts, and
that the galaxy made is the same as with clean RAM. And the jump's flash,
which must leave the display chip as the two lines of text need it.
"""
import random

from rig import ROOM_CHART, ROOM_QUAD, Rom, as_seen, report

NUSIZ0, NUSIZ1 = 0x04, 0x05
WAIT = 180                               # frames from SET OUT to a chart that listens: 3 seconds


def deal(fill):
    """-> the cartridge at its chart, how long that took, and the lines shown while it was black"""
    lab = Rom()
    if fill is not None:
        r = random.Random(fill)
        for bank in lab.m.e3ram:
            for i in range(len(bank)):
                bank[i] = r.randrange(256)
    lab.until(lab.title_ready, 300, "the title")
    lab.press(fire=True)
    start, said = lab.n, set()
    while not lab.chart_ready():
        lab.frame()
        if lab.z("room") == ROOM_CHART and lab.z("newgame") and lab.z("nstage") == 18:
            said.add(lab.text(64).strip())
        assert lab.n - start < 900, "no chart after 900 frames"
    return lab, lab.n - start, said


def main():
    r = []
    clean, took, said = deal(None)
    want = as_seen("CHARTING THE GALAXY")
    r.append((said == {want}, f"while the galaxy is made the screen says {sorted(said)}"))
    r.append((took <= WAIT, f"the chart is ready {took} frames after SET OUT, {WAIT} at most"))
    r.append((lab_text(clean) == as_seen("CHART H-9 CHARTED"), f"and then \"{lab_text(clean)}\""))
    made = [bytes(clean.m.e3ram[clean.sym[b]][:n]) for b, n in (("BANK_GAL", 0x22), ("BANK_NAMES", 500))]
    for fill in range(6):
        lab, n, _ = deal(fill)
        same = made == [bytes(lab.m.e3ram[lab.sym[b]][:k]) for b, k in (("BANK_GAL", 0x22), ("BANK_NAMES", 500))]
        r.append((not lab.bad_frames and same and n <= WAIT,
                  f"rubbish {fill}: {len(lab.bad_frames)} odd frames, ready after {n}, the same galaxy {same}"))

    clean.press("R")
    clean.press(fire=True)
    seen = set()
    for _ in range(300):
        clean.frame()
        if clean.z("room") == ROOM_QUAD and clean.z("phase") == clean.sym["P_FLASH"]:
            seen.add((clean.m.tia[NUSIZ0], clean.m.tia[NUSIZ1]))
    r.append((seen == {(6, 6)}, f"the flash leaves the text its three copies of each sprite: {seen}"))
    clean.finish(r)
    report(r)


def lab_text(lab):
    return lab.text(64).strip()


if __name__ == "__main__":
    main()
