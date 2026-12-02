# M0 test ROM 1: the jump

The first of the spec's three test ROMs (`../../SPEC.md`, "M0: three test ROMs first"). Does the jump feel like travel at 60 frames a second, on this machine? To be judged by eye, in Stella and on a television.

![The ROM, recorded in the checker](jump-rom.gif)

The recording above is from the ROM itself, every second frame. On a screen, the two sets of stars take turns and look like one denser field.

## Running it

```
make                      # build/jump.bin, a plain 4K cartridge
stella build/jump.bin     # fire jumps; after three seconds it jumps by itself; SELECT (F1) changes the tunnel
make check                # headless: timing, sound, screenshots in build/
```

In Stella, turn phosphor on (Tab, Game Properties, Display): the stars flicker between two sets.

## Four tunnels

SELECT steps the tunnel's look, to compare them. It starts on the grey rings, which Michael chose (2026-12-02): "still has the darkness of space feel as you travel".

![The grey rings](tunnel-grey.gif)

The other three, recorded in the checker, every second frame:

![Rings, grid and rays](tunnels.gif)

1. **Rings.** Rectangles opening out from the middle, a colour a line, cycling.
2. **Grey rings** (the start). The same, in a running gradient of greys.
3. **Grid.** A floor and a ceiling: rays from the vanishing point, and lines across that rush toward the viewer (a row's depth is 256 / its distance from the middle; a line is drawn where the depth crosses a multiple of 8). None within 8 rows of the middle, where they would crowd.
4. **Rays.** Five rays a quarter, dark but for streaks: each row's colour comes from its depth on a gentler curve (48 log2(48/d)), so a bright head with a tail runs out along every ray, faster as it goes.

All four are the playfield, reflected, so they are mirrored left to right and top to bottom. A build with `-DSTART_STYLE=n` starts in look n (0 to 3, in the order above), for the checker, which cannot press SELECT.

## What it shows

1. **Cruise.** Stars drift out from the middle, a planet sits in it.
2. **Spin**, 1.5 seconds. The stars stream out faster and longer, the planet shrinks away, the noise climbs.
3. **The tunnel**, 1.5 seconds. Rings of playfield open out from the middle, each line its own grey, cycling (or one of the other looks).
4. **The flash.** The whole screen white, fading in eight frames.
5. **Arrival**, 2 seconds. The stars slow, a new world grows. Then cruise again, with the new world.

## How

- **Stars:** missile 1, moved for each band of 8 lines (24 bands, one star each). Two sets of 24 take turns, frame by frame. A star moves away from the middle by its distance shifted right, so it speeds up as it goes, and is born again near the middle when it leaves. Its width (1, 2 or 4 dots) is its streak.
- **The planet:** player 0, a disc 8 dots wide drawn single, double or quad size, with a colour a line from a brightness table.
- **The tunnel:** the playfield, reflected, two lines a row. Five rings, half-widths a+17, a+13 ... a+1 playfield dots as a counts 0 to 3, three rows tall for each dot wide. Each row is the sides of the rings outside it, or a ring's edge on its own row. The bytes for a row are worked out on the line before it is shown, from tables made by `tools/tables.py`.
- **Timing:** every frame is 262 lines (checked by `make check`).

## What it found

- The positioning loop (`sec`, `sta WSYNC`, subtract 15 until it borrows, `RESM1`) put objects 8 dots left of the number given, in the checker. `XFIX` corrects it.
- A star on the last line of its band stayed on into the next band, drawn twice. Stars are now never on a band's last line.
- The tunnel first drew 191 lines: its last row returned before its second line. It now ends its own last line.

## What to judge

- Does the stream of stars read as speed? It moves only sideways (each star keeps its band), which is cheaper than true radial motion.
- The rings are rectangles, and the colour cycles by line rather than by ring. Is that warp enough, or does it want ellipses?
- Is 1.5 seconds each about right, or should the spin be longer?
