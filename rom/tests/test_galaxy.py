"""The quadrant's record and text against the model.

    python3 tests/test_galaxy.py        (make test)

For quadrants all over the galaxy, the ship is put there and fire looks at
it: the ROM walks its shift register there (forward and back, and to P-16,
the last), decodes the record, and writes its two lines. Each must be what
model/galaxy.py says: the star, the station, the nebula, the danger, the
worlds with their kinds, tech and names, and the written world.
"""
from rig import GAL, SEED, Rom, as_seen, compare, line1, line2, report, rng

PLACES = [
    "H-9",                                   # the start: TOLLGATE, a port
    "A-1", "P-16", "A-1",                    # the corners, and back across the galaxy
    "M-4", "N-5",                            # the blind spot
    "B-1", "C-1", "G-1", "J-1", "O-2", "F-1", "I-1",   # nebulae, three syllables, a dropped third,
                                             # barren rock, a station, danger 3, empty
    "H-1", "O-3", "O-8", "J-7", "F-6", "E-10", "K-11", "D-13", "B-3",
    "C-8", "L-3", "P-5", "B-15", "N-12",     # written worlds: ports, wild and edge
    "P-15", "P-16", "O-16", "H-9",
]


def main():
    lab = Rom()
    results = []
    lab.boot()
    gal = GAL.galaxy(SEED)
    for code in PLACES:
        x, y = GAL.parse(code)
        q = gal[y][x]
        lab.look(x, y)
        regq, reg = lab.z("regq"), lab.reg()
        results.append((regq == y * 16 + x and reg == rng.quadrant_state(SEED, y * 16 + x),
                        f"{code}: the register walked there (regq {regq}, ${reg:04X})"))
        bad = compare(lab.record(), q)
        results.append((not bad, f"{code}: the record is the model's" + ("; " + "; ".join(bad) if bad else "")))
        for row, want in ((lab.sym["ST_ROW"], line1(q)), (lab.sym["KN_ROW"], line2(q))):
            got = lab.text(row)
            results.append((got == as_seen(want), f"{code}: \"{got}\"" + ("" if got == as_seen(want) else f", model \"{want}\"")))
        lab.back()
    lab.finish(results)
    report(results)


if __name__ == "__main__":
    main()
