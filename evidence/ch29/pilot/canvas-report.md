# The Canvas Builder's Report, Chapter 29

29 November 2026. A fresh builder, from `canvas-brief.md`, in the worktree `pilot-canvas`, on the branch `canvas`, while the layout's builder worked in `pilot` and the journal list's in `pilot-journal-list`. The lead committed it on `canvas`, to merge into `pilot` after the layout. The harness's counters: 99 tool uses, about 54 minutes and 329,831 tokens. What it said, word for word:

---

The real canvas now draws all three new abilities, and `.\check.ps1` passed: every preset built, every check passed, and the browser check passed in Edge. It took 27 minutes, and the whole job about two hours. All 10 of the contract's pixel cases now pass on every preset, in Node too. Nothing is committed, and no contract file changed (the contract check passed).

## Draw calls for each ability
- **Glow: one draw call**, an `SDL_RenderTexture` of four corners, whatever its radius and whether turned or not. It draws a picture of the glow's fade (255 by 255, white, its transparency fading with the square of the distance, made once for each renderer), stretched over the glow's square and tinted by its color. It is a true circle and smooth at any size, and the fade matches the contract's formula at every unit. A turned glow is the same glow, drawn where the turn moves its middle. A glow with radius 0 or less, or a color with no alpha, makes no call.
- **Rounded box: one draw call**, an `SDL_RenderGeometry` with the fill and the edge in one mesh, the fill first. The curves are smoothed over one pixel of the window. Upright, the straight sides stay sharp, as `fillBox()` leaves them; turned, they are smoothed too, as a turned box's are.
  - When the edge has full alpha, the fill stops underneath it, so no fill color fringes the smoothed rim.
  - When the edge is see-through, the fill runs out to the rim under it, as the contract says.
  - With a radius of 0 or less it is exactly `fillBox()` then `outlineBox()`, two calls, as the contract requires.
- **Tinted picture: one draw call**, the same as an untinted one. Upright, it is tinted through the texture's color and alpha mods, which are set before every draw from that texture. Turned, it is tinted through the corner colors, because SDL ignores a texture's mods when it draws triangles. A plain picture is now drawn tinted white at full alpha, which leaves it exactly as before, so nothing on screen changed. A tint with no alpha makes no call.

## Files
In `C:\LCPPBBG\WITH AI\pilot-canvas`:
- **Code:** `src\screen\draw\SdlShapes.cpp` (the rounded box and the glow), `SdlPictures.cpp`, `SdlTurn.cpp`, `SdlCanvas.h`, and `SdlCanvas.cpp`, which now releases the glow's picture when it releases its other textures.
- **New tests:** `tests\canvas\CanvasLookTests.cpp`, 7 cases, added to `tests\CMakeLists.txt`. They cover:
  - curves smoothed and straight sides sharp
  - a turned rounded box drawn whole, with smoothed sides
  - a see-through edge showing the fill under it, at the sides and round the curves
  - no fill showing past a full-alpha edge
  - the glow following its fade at every unit
  - a turned glow landing where the turn takes its middle
  - a glow drawn with a second renderer
  - a picture drawn after a tinted one, upright or turned, drawn untinted
- **Documents:** the drawing layer's README, one line of `docs\ARCHITECTURE.md`, `docs\HANDOFF.md` (its "What's Next"), and `docs\MAP.md`, rewritten by the docs check.

## How the tests were proved
- All 8 new cases failed on the stand-ins before I wrote any code (the case below was dropped later).
- I then planted 11 mistakes one at a time, and each made at least one case fail.
- Two planted mistakes first went uncaught and changed the work:
  - Setting the picture's mods back to white after a tinted draw turned out to be redundant, so I took it out.
  - My see-through-edge case only looked at the straight sides, so I added a check round the curves.
- I also rendered all three at three pixels a unit and looked at them: smooth glows, clean curves, and no seam on a turned, tinted card. That throwaway case was removed afterwards.

## One gap
A picture only one pixel thin, drawn turned, is drawn the way turned text is and tinted through its texture's mods. SDL's software renderer, which the test harness uses, draws nothing at all for such a picture, tinted or not. So that one branch has no pixel test, and I dropped the case I had written for it.
