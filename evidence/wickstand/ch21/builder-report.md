# The Builder's Report, Wickstand's Chapter 21

26 November 2026. A fresh builder, from `brief.md`, in `wickstand-look` on the branch `look`, one of three builders working at once from Chapter 15. The harness's counters: 80 tool uses, about 25 minutes and 358,921 tokens. What it said, word for word:

---

The look now draws the lit cave from the art's pictures, and every word is in the game's own font. I didn't stage or commit anything. `.\check.cmd` ended with "check: all 3 presets built, and every check passed with each" and exited with 0. No golden run's fingerprint changed and no contract file was touched.

**The pictures.** I took them unseen at 1280 by 720, with the offscreen and dummy drivers, so no window showed and no sound played. They're in `C:\LCPPBBG\WITH AI\wickstand-look\out\shots\`, which git ignores:
- `start.png`: two seconds into a run.
- `busy_ring.png`, `busy_rush.png`, `busy_later.png`, `busy_after.png`: the busy minute after a dev-screen skip to 2:30. The ring's red eyes wait in the dark, the first bats come in with their banner, then the crowd rushes in.
- `falling.png` and `end.png`: the run's end. The lamp is out, red eyes ring the fallen caver, and the tally shows.
- `title.png` and `cards.png` as well.

The program that took them is throwaway, kept in my scratchpad, not the repo: `%USERPROFILE%\AppData\Local\Temp\claude\f19dc5029dbf70e5\37660157-a47c-47c9-989a-83d24ed3b130\scratchpad\shots\shots.cpp`.

**What I built**
- **The art (`src/art`).** All 26 pictures are drawn in code at any size the look asks for, from shapes, gradients and noise, with no image files. The floor and rock tiles repeat without a seam, and the font is the prototype's capitals. The art's front tests pass unchanged.
- **The look (`src/look`)** is carried over from the prototype's drawing:
  - The world is drawn first. Then a light map at half size is multiplied over it: a cold, nearly black dark, the lamp's warm pool, and shadows cut out behind the stalagmites. Then everything that glows is added on top: the flame, sparks, fungus, eyes, the lost cavers' brass, embers, the bat's tell ring and the pick's sweep.
  - The effects are in too: ichor, dust, footprints, stains, flashes, the shake, the red at the edges, the health trail behind the bar, and dust in the lamplight.
  - The floor's dressing is laid out from each run's seed, using the look's own random numbers.
- **New look files:** `effects.cpp`, `light.cpp`, and `fit.h` with `fit.cpp`, which holds where each word goes and how it wraps.
- **The fit test.** `tests/look_fit_tests.cpp` checks that every word uses the font's letters and fits its place. That covers the banners at twice the size, the title and end lines, each card's name and sentence above its pips, the HUD counts, and the dev screen's lines. The tests are picked up by the existing file pattern, so `CMakeLists.txt` is unchanged.
- **New words in `words.h`:** the title's tagline and three lines on how to play, the win banner "The dark draws back.", and the run-end headings and tally names.

**What I chose**
- The look packs the art's pictures into one texture of its own, asking the art for a disc and a ring at every whole size up to 64 pixels, so circles stay crisp.
- The flicker exists only in the drawing, never in the rules.
- The lost cavers' remains are drawn upright rather than turned at random.
- **Left out, because nothing feeds them yet:**
  - drips and ripples (the rules have no drip events);
  - glowcaps (the world has none, though the art draws the picture);
  - the notes at the foot of the view;
  - the pause screen;
  - the best time on the title (no save yet).

**For you to decide**
1. The run's end screen is a stand-in. It shows the heading, how long you lasted, the tally and "Press Enter to go again" once the flow lets a press go again, one second after the end, and the HUD is hidden then. The design wants the results 3.4 or 4.5 seconds after the end, and the view drifting up after a fall, which needs the flow's timing. Should I keep it as is until then?
2. The three how-to-play lines on the title are my own wording; I left out Esc and M because those keys have no screen yet. Are they right?
3. A stalagmite right beside the caver throws a very large black wedge of shadow (see `busy_after.png`). That follows the design, but I could soften it if it reads too harshly.

**To add to AGENTS.md and the architecture once this is merged**
- `look/paint.h` holds the batch and the brush, which keeps the art's pictures as textures.
- `look/fit.h` holds the words' places; the test shares those numbers with the look, so change a place there.
- A picture of the game can be taken unseen by playing the real flow and look under the offscreen driver and reading the window back as a PNG.
