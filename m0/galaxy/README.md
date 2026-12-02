# M0 test ROM 2: walking a generated galaxy

The second of the spec's three test ROMs (`../../SPEC.md`, "M0: three test ROMs first"). Does a galaxy made from a seed feel varied enough, and large enough, to explore? And does Pitfall!'s trick work at this size, on this machine?

![Walking from H-8 to I-8, recorded in the checker](walk.gif)

## Running it

```
make                      # build/galaxy.bin, a plain 4K cartridge
stella build/galaxy.bin   # the stick points at a neighbour; fire jumps there
python3 tools/walk_test.py   # the ROM against the model, jump by jump
make model                # the galaxy as tools/galaxy.py makes it
make check                # headless: timing, screenshots in build/
```

## What it shows

You start at H-8, in the middle of a galaxy of 16 by 16 quadrants, A-1 to P-16.

- **The quadrant:** its star, red dwarf, yellow, white or blue giant, in its colour and size; up to three worlds under it; a station (the small bar, top right) if there is one; a thin violet nebula if there is one; and the background stars, which take a tint from the star.
- **The codes underneath:** where you are on the left, and where the stick points on the right. Their colour is how dangerous the quadrant is: white, yellow, orange, red.
- **The stick** points at the next quadrant across or up and down; the code on the right shows which.
- **Fire** jumps there: the stars part and stream out as the star shrinks away; a second of deep space, the stars at full speed and nothing in the middle; the flash; then the stars slow as the new quadrant's star grows to its size, and its worlds and station appear. Michael's choice, 2026-12-02: no tunnel. `make` with `-DRINGS` puts the grey rings back in place of deep space.

## How the galaxy is made

Nothing is stored. A 16-bit shift register (taps $B400, all 65,535 states) is stepped from the seed $ACE1, 8 steps a quadrant, so quadrant q (y * 16 + x) is the state after 8 * (q + 1) steps. Its two bytes say what is there:

| Bits | What |
| --- | --- |
| Low byte, 0-1 | The star: red dwarf, yellow, white, blue giant |
| Low byte, 2-3 | How many worlds, 0 to 3 |
| Low byte, 4 | A station |
| Low byte, 5 | A nebula (high byte, bit 7: which of two shapes) |
| Low byte, 6-7 | How dangerous, 0 to 3 |
| High byte | Where the worlds and the station sit, and the star's place |

A step can be undone exactly, so walking is cheap: right is 8 steps on, left 8 back, down 128 on, up 128 back, taken 8 a frame while the jump plays. That is Pitfall!'s trick (David Crane, 1982: 255 screens from an 8-bit register), with 16 bits so the 256 quadrants never repeat.

The top of the galaxy, as `make model` prints it (r y w B: the star, then the worlds, S a station, N a nebula, ! for each step of danger):

```
      A       B       C       D       E       F       G       H
   1  r1..!!! w0.N!   B2SN    y3..    B2SN!!  B1SN!   B3S.    B3SN!!
   2  y1..!!  B2..!!! r2..!   w1.N!!  y0.N    w1SN!!! r3S.!!! w0SN!!
   3  y3S.!!  r0S.!!  y3.N    w2.N    w0SN!!  r1SN!   y3.N!!  r3.N!!!
```

Over the 256: 61 red dwarfs, 59 yellow, 77 white, 59 blue giants. Danger, stations and nebulae come out about half the time each, which is more than a game would want; the bits are a test's, not a game's.

## Checked

- `tools/galaxy.py` proves the register runs all 65,535 states and that a step back undoes a step on.
- `tools/walk_test.py` jumps right, down, left, up, down, down, right in the lab kit's emulator. After every arrival the ROM's register is the model's for the quadrant it says it is in. Round the loop and back at H-8, the register is $57AF again. All 2,260 frames are 262 lines.

## What it found

- The codes' row loop ran a line long at the end of each row of letters, 4 lines a frame. Counting lines directly fixed it.
- Building the codes' playfield bytes above the picture, with the stars moving, ran past the timer: frames of 277 to 294 lines. They are built below the picture now, where there is time.
- The background stars are missile 0, so they share player 0's colour: the star's. That turned out well: each quadrant's starfield is tinted by its star.
- A nebula as dense blocks looked like two monsters. A thin checkerboard in dim violet reads as gas.
- Taking the rings out moved the code a few bytes, and the stars' positioning loop then branched back across a page boundary: a cycle more each time round, so a band's first line ran long when its star was far right, 263-line frames. The loop is now kept inside a page, and the build stops if it ever crosses one (both positioning loops).

## What to judge

- Does moving from quadrant to quadrant feel like crossing a galaxy?
- Do the quadrants feel different enough from each other, with only a star, worlds, a station and a nebula?
- The codes, H-8 and I-8: legible enough in chunky playfield letters, or is the lab kit's finer text wanted already?
