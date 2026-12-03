"""The shift register, as the 6507 runs it (decisions 1).

One 16-bit Galois shift register does three jobs:

- **The galaxy.** Quadrant q is the state 8 * (q + 1) steps from the seed
  (Pitfall!'s trick, m0/galaxy). A step can be undone, so walking is cheap.
- **The world over time.** `mix` stirs a few small numbers (a world, a good,
  a day) into a state by exclusive-or and 8 steps each. Prices, shortages,
  raiders and job boards are `mix` of the seed, the place and the day, so
  nothing about them is stored, and the news, which is the world as it was
  days ago, is the same sum with an older day in it.
- **The coin** for what happens to the ship (a raid on arrival, a fight),
  stepped 8 times a draw, as Collateral's is.

Every rule says what it draws and in what order. The ROM must do the same.
"""

TAPS = 0xB400
START = 0xACE1                  # mix's starting state, and the register's if it ever hits 0


def step(s):
    return (s >> 1) ^ (TAPS if s & 1 else 0)


def back(s):
    if s & 0x8000:
        return ((s ^ TAPS) << 1 | 1) & 0xFFFF
    return (s << 1) & 0xFFFF


def quadrant_state(seed, q):
    """Quadrant q's two bytes: 8 * (q + 1) steps from the seed."""
    s = (seed & 0xFFFF) or START
    for _ in range(8 * (q + 1)):
        s = step(s)
    return s


def mix(*vals):
    """A 16-bit number from small ones: each exclusive-ored into the state
    (as two bytes, low then high) and stirred 8 steps."""
    s = START
    for v in vals:
        for byte in (v & 0xFF, (v >> 8) & 0xFF):
            s ^= byte
            for _ in range(8):
                s = step(s)
            s = s or START
    return s


class Coin:
    def __init__(self, seed):
        self.s = (seed & 0xFFFF) or START

    def rand8(self):
        for _ in range(8):
            self.s = step(self.s)
        return self.s & 0xFF

    def below(self, n):
        """0..n-1 from a byte: (byte * n) >> 8, no division."""
        return (self.rand8() * n) >> 8

    def chance(self, k):
        """True k times in 256."""
        return self.rand8() < k
