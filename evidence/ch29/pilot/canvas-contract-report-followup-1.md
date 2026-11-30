# The Canvas Contract Writer's Follow-up, Chapter 29

29 November 2026. The same contract writer, from the lead's decisions on its report: the darkness switched to a tint color, and the new pixel cases held to their hash. The lead reviewed the contract and committed it on `canvas` as the contract's own commit. The harness's counters for the follow-up: 44 tool uses and about 17 minutes; its token count, 480,247, is the whole session's. What it said, word for word:

---

I've made both changes you decided on. The darkness is now a tint color, and the shape tests are held to their hash. With the stand-ins back, `.\check.ps1` stops at windows-debug as expected, because `canvas_tests` fails its 10 new cases. Nothing is committed, and nothing outside `pilot-canvas` was touched.

## What changed
- **The call:** `Canvas.h` now has `drawPicture(name, box, Color tint)`. It multiplies each pixel's red, green, blue and alpha by the tint's, over 255. White at full alpha draws the picture as it was, a gray darkens it, black makes a silhouette, a red-leaning tint reddens it, lower alpha fades it, and zero alpha draws nothing. A missing picture is still the labeled box, untinted. The stand-in in `SdlCanvas.h` and `SdlPictures.cpp` takes the new signature.
- **Recording canvas:** `RecordingCanvas.h` and `.cpp` record a `tint` on each picture. A picture drawn with no tint is recorded as white at full alpha, so it matches one drawn with that tint exactly. `CallText.cpp` adds ", tint rrggbbaa" to the description, e.g. ", tint 404040ff".
- **Contract cases** in `Chapter29CanvasTests.cpp`:
  - The first case now checks that a tinted picture is recorded as a picture with its tint.
  - The second checks that white at full alpha is recorded the same as no tint, and that darkened, reddened, faded and combined tints are each recorded whole, alpha included.
  - The order-and-turns case now draws with a tint and checks it.
- **Pixel cases** in `CanvasShapeTests.cpp`. The four picture cases became six:
  - white at full alpha draws exactly as `drawPicture()`
  - darkening by a gray, evenly and by as much as the tint says
  - a black silhouette that leaves clear areas clear
  - reddening, where red is kept and green and blue are taken down
  - fading, where the white beneath shows through and zero alpha draws nothing
  - a turned picture tinted through its corner colors, both darkened and faded
- **The hash:** `tests/CheckContracts.cmake` now holds `tests/canvas/CanvasShapeTests.cpp`. The hash list was rewritten and covers 178 files. `CanvasTurnTests.cpp` is untouched.
- **Documents:** the decisions entry was rewritten for the tint, and records that light that adds waits until the cave's life is built. The drawing layer's README, the architecture doc and the map were updated to match.

## How the changed cases were proved
- **Throwaway code passed everything.** It set the texture's color and alpha tint for upright pictures, and carried both through the corner colors for turned ones. All 44 harness cases passed on Windows, and in Node with the 5 contract cases.
- **Each changed case failed under a planted mistake:**
  - white tint capped at 250 → the white case failed
  - grays applied only halfway → the darkening case failed
  - black tint also filling the clear part → the silhouette case failed
  - the tint's red used for all three colors → the reddening case failed
  - the tint's alpha ignored → the fading case failed
  - turned pictures ignoring the tint → the turned case failed
  - for the recording canvas: tint recorded as white, alpha dropped, and the picture not recorded each failed their cases

  Two of the plants also tripped glow cases, because the shapes' proof code reuses those plant numbers.
- **Then the throwaway came out.** The stand-ins are back, with fresh file times so the builds really recompiled them this time. A copy of the proof code is in `out\canvas-proof\`, which git ignores.

## Results with the stand-ins
The same 10 cases fail in every preset: the six tinted-picture cases, the two glow cases and the two rounded-box cases. Everything else passes.

| Run | Result |
|---|---|
| `.\check.ps1` | Stops at windows-debug: `tests` and `book_tests` pass, `canvas_tests` fails its 10 new cases |
| windows-release, windows-asan | Every check passes except `canvas_tests`, with the same 10 failures |
| web | Every check passes except `canvas_tests`, with the same 10 failures |
| `tests` | 848 of 848 pass, on Windows and in Node |
| `book_tests` | Passes, on Windows and in Node |
