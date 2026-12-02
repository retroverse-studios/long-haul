"""The galaxy generator, as the test ROM runs it: python3 tools/galaxy.py

A 16-bit Galois shift register (taps $B400, all 65,535 states) stepped from
a seed: quadrant q (y * 16 + x) is the state after 8 * (q + 1) steps. A step
is reversible, so the ROM walks: right is 8 steps on, left 8 back, down 128
on, up 128 back. Nothing is stored. Pitfall! walks its 255 screens the same
way with an 8-bit register.

The state's low byte b0 and high byte b1 say what is in the quadrant:

    b0 bits 0-1  the star: red dwarf, yellow, white, blue giant
    b0 bits 2-3  how many worlds, 0-3
    b0 bit 4     a station
    b0 bit 5     a nebula (b1 bit 7: which of two shapes)
    b0 bits 6-7  how dangerous, 0-3
    b1 bits 0-4  where the worlds start; bits 5-6 where the station is

Run, it checks that stepping back undoes stepping on, and prints the map.
"""
SEED = 0xACE1
TAPS = 0xB400
STEPS = 8
STARS = ["RED DWARF", "YELLOW", "WHITE", "BLUE GIANT"]


def step(s):
    return (s >> 1) ^ (TAPS if s & 1 else 0)


def back(s):
    if s & 0x8000:
        return ((s ^ TAPS) << 1 | 1) & 0xFFFF
    return (s << 1) & 0xFFFF


def state(q, seed=SEED):
    s = seed
    for _ in range(STEPS * (q + 1)):
        s = step(s)
    return s


def decode(s):
    b0, b1 = s & 0xFF, s >> 8
    return {"star": b0 & 3, "worlds": b0 >> 2 & 3, "station": b0 >> 4 & 1,
            "nebula": b0 >> 5 & 1, "danger": b0 >> 6, "b1": b1}


def code(x, y):
    return f"{'ABCDEFGHIJKLMNOP'[x]}-{y + 1}"


def main():
    s = SEED
    for _ in range(1000):
        assert back(step(s)) == s
        s = step(s)
    seen = set()
    s = SEED
    for _ in range(65535):
        seen.add(s)
        s = step(s)
    assert s == SEED and len(seen) == 65535, "not the full cycle"
    print("step and back agree; the register runs all 65,535 states")
    print()
    print("The galaxy from seed $%04X: the star (r y w B), worlds, S a station," % SEED)
    print("N a nebula, ! for each step of danger")
    print()
    print("      " + "".join(f"{c:<8}" for c in "ABCDEFGHIJKLMNOP"))
    counts = {}
    for y in range(16):
        row = []
        for x in range(16):
            d = decode(state(y * 16 + x))
            cell = "rywB"[d["star"]] + str(d["worlds"]) + ("S" if d["station"] else ".") \
                + ("N" if d["nebula"] else ".") + "!" * d["danger"]
            row.append(f"{cell:<8}")
            counts[d["star"]] = counts.get(d["star"], 0) + 1
        print(f"{y + 1:>4}  " + "".join(row))
    print()
    print("stars: " + ", ".join(f"{STARS[k]} {v}" for k, v in sorted(counts.items())))


if __name__ == "__main__":
    main()
