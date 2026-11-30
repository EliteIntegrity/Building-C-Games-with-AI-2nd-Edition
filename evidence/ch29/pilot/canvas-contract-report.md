# The Canvas Contract Writer's Report, Chapter 29

29 November 2026. A fresh contract writer, from `canvas-contract-brief.md`, in a worktree of its own, `pilot-canvas`, on the branch `canvas`, while Job 0's builder split the card table's files in `pilot`. On its four questions, the lead's decisions: hold the new pixel tests to a hash; switch the darkness to a tint color that multiplies red, green, blue and alpha, so one call darkens, reddens and fades; leave light that adds until the cave's life is built; and the handover's removed line was no longer pending. Its follow-up made the switch, in `canvas-contract-report-followup-1.md`. The harness's counters at its hand-back stood at 191 tool uses, 427,918 tokens and 2,153,869 ms, about 36 minutes. What it said, word for word:

---

The contract is written, uncommitted, in `C:\LCPPBBG\WITH AI\pilot-canvas` on the branch `canvas`. The real canvas has stand-ins that build and draw nothing, so `canvas_tests` fails exactly its 8 new cases and every other check passes. It took well under the two hours.

## What I added, and why
I added three calls to `src/screen/draw/Canvas.h`, all in whole game units:
- **`drawPicture(name, box, darkness)`:** a darkness from 0 to 255. It multiplies the picture's red, green and blue by (255 − darkness)/255 and leaves its alpha alone. So 0 draws the picture as it was, and 255 draws a black silhouette that stays clear where the picture is clear. The recording canvas records it as an ordinary picture with its darkness, so every test that finds a figure by its picture still finds it once Job 4 darkens the figures.
- **`drawRoundedBox(box, radius, fill, edge, thickness)`:** one call that fills and edges the bubble. A radius of 0 draws exactly what `fillBox()` and then `outlineBox()` draw. A radius past half the box is taken as half. A color with no alpha leaves its part out, so a box can be filled only or edged only.
- **`drawGlow(middle, radius, color)`:** a soft round shape. It covers at the color's alpha × (1 − d/radius)², which is the full alpha at the middle, a quarter halfway out and nothing at the edge. This is the falloff the first build's glow used.

I didn't use the first build's `triangles()` with a blend, for three reasons:
- Triangles can't darken a picture without darkening what's around it, so a darkness was needed anyway.
- With corners on whole units, a dust speck can't be made round.
- The recording canvas could only record a heap of corners, so no screen's test could see a glow or a rounded box.

Everything else in the contract follows from those calls:
- **Recording canvas:** `tests/contracts/RecordingCanvas.h` and `.cpp` gain two new kinds of call (rounded box and glow) and four new fields (`darkness`, `radius`, `edge`, `middle`). `CallText.cpp` writes them out in failure messages.
- **Contract cases:** 5, in the new `tests/contracts/Chapter29CanvasTests.cpp`.
- **Pixel cases:** 8, in the new `tests/canvas/CanvasShapeTests.cpp`.
- **Stand-ins:** in `SdlPictures.cpp` and the new `SdlShapes.cpp`, declared in `SdlCanvas.h`.
- **Hash list:** rewritten (177 files), and the map rewritten.
- **Documents:** the drawing layer's README, the architecture doc, a decisions entry dated 29 November, and the handover.

Two things the builder needs to know:
- **The test renderer moves shapes slightly.** SDL's software renderer, which the pixel tests draw with, rounds every triangle corner down to a whole pixel. A glow or a curve lands up to a unit up and to the left, so those checks leave a unit of room.
- **A turned darkened picture needs special handling.** SDL ignores a texture's color tint when it draws triangles, and a turned picture is drawn as triangles. So it must be darkened through its corner colors in `drawTurned()`. I added an eighth pixel case for this; it wasn't in your list.

## How each test was proved
- **Throwaway code passed everything.** I wrote real drawing code (triangle meshes and a texture tint) and it passed all 8 pixel cases and the 5 contract cases on Windows and in Node.
- **Each planted mistake failed its own test.** For the pixel cases:
  - darkness 0 still tinting the picture
  - full darkness filling the clear part
  - darkness halved
  - the glow fading in a straight line instead of the square
  - the glow ignoring its color's alpha
  - corners left square
  - radius not capped at half the box
  - a turned picture left undarkened

  For the recording canvas:
  - darkness not recorded
  - darkness clamped to 0–255
  - the edge recorded as the fill
  - the glow's square one unit too wide
  - the glow not recorded
- **Then I took the throwaway code out** and restored the stand-ins. A copy is kept in `out\canvas-proof\`, which git ignores.

## The final runs, with the stand-ins
| What | Result |
|---|---|
| `.\check.ps1` | Stops at windows-debug, as expected: `tests` and `book_tests` pass, `canvas_tests` fails its 8 new cases |
| windows-release and windows-asan (the loop in `AGENTS.md`) | Every check passes except `canvas_tests`, with the same 8 |
| web, run by me | Every check passes except `canvas_tests`, with the same 8 |
| `tests` | 848 of 848 pass on Windows and in Node |
| `book_tests` | Passes on Windows and in Node; its 18 failed assertions are in the already-marked book tests |

## Decisions for you
1. **Hold the pixel tests to a hash?** `tests/canvas/CanvasShapeTests.cpp` isn't held to one, the same as `CanvasTurnTests.cpp`. I recommend yes: it's one line in `CheckContracts.cmake`, and without it a builder could loosen the tests.
2. **A darkness, or a tint color?** The look survey also wants figures reddened when hit and faded as they fall, and a darkness can't do either. A tint color in the same single call would cover all three. I recommend switching now if you want those this round; otherwise keep the darkness.
3. **Light that adds is left out.** Glows blend like every other color, whereas the first build's embers added light. I recommend judging that once the cave's life is built.
4. **The handover.** `HANDOFF.md` was at the docs check's 100-line limit, so to fit the canvas note I removed two things I took to be no longer true. One was the old worktrees "gone, or going" (they're gone). The other was "the owner's look at the seams' changes" as the next step. Please restore that one if it's still pending. The Job 0 builder is editing the same file in `pilot`, so the merge will need care.
