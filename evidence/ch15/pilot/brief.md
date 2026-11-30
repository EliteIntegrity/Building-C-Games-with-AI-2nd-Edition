Chapter 15's contract is in place: the drawing layer's header,
`src/screen/draw/Canvas.h`. From the next chapter, three builders work at
once, and the run's screens and the card table will both draw through it,
so it's frozen. SDL3_ttf is in `third_party`, with the Roboto Mono font
and its licence.

- Make the drawing layer behind `Canvas.h`, with SDL and SDL3_ttf. It
  draws text in Roboto Mono, boxes, lines and pictures in game units, and
  the lamplight closing in as the Light falls. Run the contract's rule
  checks on it too, in a harness of its own, since its wrapping is written
  again.
- Start the screen part, `src/screen`, as `docs/ARCHITECTURE.md`
  describes, and move the game's debug screens into it, drawing only
  through a Canvas. Give it a folder for the run's screens and one for
  the card table, so two builders can work on them at once without
  touching the same files. Add a check that no screen outside the
  drawing layer calls SDL's drawing or text functions.
- Let the tests draw a screen on a Canvas that records what's drawn, with
  no window, and test one screen that way.
