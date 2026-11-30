From the next job, two builders work on Wickstand at once, each in a
working copy of its own: one on its look, drawn in code, and one on its
sound, made in code from recipes. Before they start, write down and freeze
what the parts they share offer each other, or each would invent its own.
As before, write the fronts only, with the tests that pin them, and no
more code behind them than keeps today's game as it is.

Read `docs/DESIGN.md` first, its sections on the screen and the sound, and
`docs/ARCHITECTURE.md`. Where they're silent, decide, and say so.

- **The sound,** in `src/sound/sound.h`. It hears what happened in each
  step, from the run's events and the flow's moments, and makes every
  sound the design's table lists from waves and noise, with no SDL. Name
  each of the design's sounds, so the sound builder writes one recipe for
  each. It renders samples when asked, as it does now, and the sound can
  be turned off and on, which the run's save keeps.
- **The art,** in `src/art/art.h`. It draws every picture and the font into
  images in memory, by name, at the sizes the look asks for, with no SDL.
  Name the pictures the design's screen needs, so the look builder draws
  one for each.
- **The program:** wire both in today. The app opens the speakers and
  feeds them the sound's samples, and hands the sound each step's events.
  With today's silent sound and plain pictures, the game must look and
  sound exactly as it does now.

Then write the tests of what each front promises that a test can check
with no speakers and no screen: that the same events make the same
samples, that a sound turned off makes silence, that each named sound and
picture exists, and that a picture has the size the look asks for. Add the
two fronts to the contract's list. Every earlier test and check must still
pass, `.\check.cmd` included, and no golden run's fingerprint may change.

When you're done, tell me what you wrote, what you chose that this brief
didn't say, and anything the two builders should know.
