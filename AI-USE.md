# How Long Haul is made

Long Haul is made with the help of generative AI models. This page says what they do, what Michael Borck does, and how the work is checked.

## Who does what

The game is Michael Borck's: the idea, its direction, and every decision about what goes in. The spec, the Python model, the 6507 assembly, the test programs, the tools that draw the mock-ups and the pictures, and most of the writing (the README, the decision notes, the manual, the companion books, the landing page and this page) are developed with generative AI models, working under his direction. He reviews, edits and approves all of it, and decides what goes into the game. He checks the work by playing it and does not review the code line by line; the automated checks do that job. Where the AI recommends something, he makes the call.

## The voyage report

The cartridge can show its voyage as a square code for a phone. Generative AI models worked out what the code holds, wrote the ledger and the code's drawing in assembly, and made the page that opens, which is in the studio's [reports project](https://github.com/retroverse-studios/reports). Michael Borck asked for a page of instructions with a code to the manual, as his other games have, and chose the report from a list of suggestions.

## The song

*As Old as the Trip*, the song on the game's page, is not in the cartridge. Generative AI models wrote its words, from the spec and the landing page, and made its music and singing. Michael Borck picked it by ear from three takes. [How the song was made](https://third-voice.retroverse.studio/making-of.html) is told in the Third Voice project, which keeps a song for each game.

## The trailer

The trailer at the top of the game's page was made with [Trailerwright](https://github.com/retroverse-studios/trailerwright). The gameplay in it is recorded from the cartridge, played by a program. Generative AI models wrote the narration and made the paintings, the music and the voice. Michael Borck chose the style, watched the first versions of the studio's trailers and asked for changes. [How the trailers are made](https://trailerwright.retroverse.studio/making-trailers.html).

## How the work is checked

He has played Long Haul, as far as it is built, in Stella, in the browser, and from a Harmony cartridge on a real Atari 2600, at each stage as it was built. He also has an UnoCart and a Wi-Fi cartridge, and will test on those next.

AI output is not trusted because it looks right. Every part of the cartridge is checked by programs, on every build:

- **A reference model.** `model/` is the whole game in Python. The cartridge must match it: the galaxy, each quadrant's worlds and names, the prices, the jobs, and every line of text.
- **The codes.** The voyage's ledger is compared with one in Python after each of more than a thousand chance events, and every square of the codes on the screen with the squares they should be. A QR reader then reads them.
- **A cycle-exact emulator.** The tests in `rom/tests/` run the cartridge in a 6507 emulator written in Python, read its RAM, and compare it with the model.
- **Every frame is 262 lines.** The tests count the TV lines of every frame they run. A frame that runs long fails the build.
- **Bounds and the stack.** The tests check that no read or write strays outside memory, and that the stack never runs into a room's variables.

`make test` in `rom/` runs all of it. When the checks and the code disagree, the code is fixed, not the check.

Mistakes may remain. If you find one, please [open an issue](https://github.com/retroverse-studios/long-haul/issues) or send a pull request.

## What is marked

Commits made with an AI's help end with a `Co-Authored-By` trailer that names the model. Nearly all of the project's commits carry one, and a few early ones do not.

## Other people's work

The games Long Haul takes ideas from are named in `PRIOR-ART.md`. No code, art or text from another game is copied in. The browser player is 6502.ts by Christian Speckner (MIT licence).
