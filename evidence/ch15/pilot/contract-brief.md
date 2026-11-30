Write the contract for Chapter 15: the drawing layer that every screen will share. From the next chapter, three builders work at once, each in a working copy of its own: one on the run and its screens, one on the card table, and one on the data. Two of them draw on the screen, so before they start they need one drawing layer, frozen, or each would write its own. As before, write the contract only, with no code behind the header.

First, copy two libraries from the book's repository, `contracts/third_party`, into `third_party` as they are, with their licenses: `SDL3_ttf`, SDL's library for drawing text from a font, version 3.2.2, and `RobotoMono`, the font, in its Light and SemiBold weights. The architecture already lets the drawing layer use SDL_ttf.

Then read `docs/DESIGN.md` and `docs/ARCHITECTURE.md`. The drawing layer draws in the game's own 1280 by 720 units, whatever the window's size, and it knows nothing about cards, fights or runs, only text, boxes and pictures. A screen draws only through it, so a test can hand a screen one that records what it drew, and check that without a window.

Later chapters build on these names, so your contract must use them:
- In a new `src/screen/draw/Canvas.h`, in the namespace `screen::draw`: a `Color`, a `Box` in the game's units, a `TextSize`, an `Align`, and a `Span`, a piece of text with its own color and weight, so that a line can mix them.
- A `Canvas`, an interface every screen draws through. It fills and outlines boxes, draws lines, and draws text in a box, sized and aligned. It wraps text to a width, and gives a line's width and the height of a line. It draws a line made of spans, and wraps spans. It draws a picture by name into a box, where a missing picture draws as a labeled box, as the architecture says. And it lights the whole screen by the lamp's Light.
- A canvas that records what's drawn, for tests, in `tests`, with the helpers a screen's test needs to find what was drawn where.

Then write the tests: the recording canvas records each call as it was made, wrapping text and spans breaks where it should at a given width, and a missing picture is drawn as a labeled box. The real canvas's measurements of the font are the builder's to make, so test them through the recording canvas's rules only where they don't depend on the font. Every earlier test must still pass, and `check.ps1` must stay as the standing orders say for a contract job.

When you're done, tell me what you wrote, what you chose that this brief didn't say, what you left for the builder, and anything you think the contract should settle but couldn't.
