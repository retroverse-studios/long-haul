# M0 test ROM 3: a world beside text

The last of the spec's three test ROMs (`../../SPEC.md`, "M0: three test ROMs first"): the orbit screen of the mock-ups. Can the 2600 show twelve columns of text and a large world side by side?

![The ROM, in the checker](orbit.png)

## Running it

```
make                      # build/orbit.bin, a plain 4K cartridge, one still screen
stella build/orbit.bin
make check                # headless: timing and a screenshot
```

## How

The two halves of the screen are drawn by different parts of the chip, on every line.

- **The text** is the 48-dot trick: both players, three copies each, close together, delayed (VDELP0/1). A line of text is six bytes, two of the lab kit's 3-dot letters a byte, so 12 columns. The last four bytes go in at fixed cycles (stores ending 33, 36, 39 and 42) as the beam crosses the copies.
- **The world** is the playfield, reflected, so it fills the right half. Its mirror image in the left half is drawn in black: the playfield's colour is set to black at the start of each line and to the world's colour in the middle (a store ending at cycle 51 or 52, before the world begins at clock 92).
- **Two lines a row.** Line B shows a row of text. Line A, before it, shows none: it blanks the players, puts in the world's row, and stores the row's first three bytes once the text block has passed. So the text has a dark line between its rows, which is how the lab kit's text looks too.
- **Tables** (`tools/tables.py`) hold the text, already in bytes, and the world's playfield and colour a row. They sit two to a page, so no read in the kernel crosses a page and moves a timed store.

Every frame is 262 lines.

## What it found

- **Where the text can be.** A sweep of the block's left edge from 13 to 24 showed every column right from 14 to 20, and the second letter of each pair taking dots from the fifth at 21 and over. The ROM uses 17, the middle (`-DTXV=n` builds another place).
- **The world's right edge** needs PF0 as well as PF1 and PF2. Without it the world was cut flat at clock 144.
- **The text here is fixed.** The ROM holds the bytes ready made. The game's text changes (prices, names, how old the news is), so the game builds the bytes in RAM, as the lab kit's text does in its cartridge RAM. That is the next question for this screen, not a doubt about the picture.

## What to judge

- Does it read as the mock-up's orbit screen (mock-up 3)?
- The world: big enough, round enough? It is 64 clocks across, about 100 lines tall, banded a colour a row.
- The text: the lab kit's letters with a dark line between rows. Legible on a television?
