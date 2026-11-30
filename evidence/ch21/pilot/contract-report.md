# The Contract Writer's Report, Chapter 21

26 November 2026. A fresh contract writer, from `contract-brief.md`, on `pilot`. The harness's counters: 90 tool uses, about 29 minutes and 315,258 tokens. What it said, word for word:

---

I've written the Chapter 21 contract: the picture list, pictures fitted to their boxes at their own shape, the tests and a CTest check. Nothing is staged or committed. Every preset builds, every CTest check passes on all three presets, and the only failures are four new contract tests waiting for code that hasn't been written yet. No window was shown, no sound played, and the two source folders weren't changed.

**Which tests fail, and why**

`book_tests.exe` passes in full, apart from the four marked failures, as before. In `tests.exe`, 622 of 626 test cases pass. The four that fail, all in `Chapter21ListTests.cpp`, each call a function whose stand-in returns nothing, in `src/screen/Pictures.cpp`:
- "A picture is found by its whole name, and only by that": `findPicture()`.
- "Every card shows a picture in the list, a mended card its card's": `cardPicture()`.
- "A mended form two cards name shows the first one's picture, and one no card names shows its own name": `cardPicture()`.
- "Every enemy shows its picture, and every fight its zone's cave, or the boss's": `enemyPicture()` and `cavePicture()`.

**What I wrote**

- **Pictures:** 103 files copied byte for byte into `assets/pictures`. From the first build: the caver, the title, the four caves, 25 cards and 15 creatures. From delivery 005: all 57. Creatures went into `enemies/`, cards into `cards/`.
- **`src/screen/Pictures.h`, a new shared header:** it lists all 103 pictures, each named as its file is, with its size and whether it has a background (`Transparent` or `Painted`). It also declares the four functions above.
- **`Canvas.h`:**
  - `drawPicture()` now fits a picture inside its box at its own shape, never stretched.
  - A new `fittedBox()` gives the exact box a picture is drawn in.
  - A missing picture is still a labeled box filling the whole box.
- **Recording canvas:** a test can give it a picture's size with `addPicture()`, and each picture call records `drawn`, the box it was fitted into. `giveEveryPicture()`, in `tests/contracts/PictureFiles.h`, hands it the whole list.
- **New contract tests:**
  - `Chapter21ListTests.cpp`: the list against the data and the orders.
  - `Chapter21FileTests.cpp`: every file exists, is a PNG at its size, and nothing extra is in the folder.
  - `Chapter21FitTests.cpp`: fitting, and that every picture keeps its shape in a dozen boxes.
- **Pixel test:** `tests/canvas/CanvasPictureFileTests.cpp` reads every picture's pixels with SDL. A cut-out picture must have clear corners and an opaque pixel on its bottom row; a painted one must have no transparent pixel.
- **The check:** `tests/CheckPictures.cmake`, run by CTest as `pictures`. It works from the orders, not the list, so the two can't drift wrong together. It fails on a file that isn't a PNG, a wrong name, a mended card's picture, a wrong size, a cut-out picture with no alpha channel, or a missing picture. On a scratch folder of deliberately wrong pictures it caught every kind.
- **Supporting changes:**
  - `SharedHeaders.cmake`, `CheckIncludes.cmake` and `CheckContracts.cmake` know the new shared header.
  - The CMake lists gained the new files and the check.
  - `contracts.sha256` was rewritten.
  - `AGENTS.md`, `ARCHITECTURE.md` and `DECISIONS.md` were updated.

**Earlier tests I changed**

- **`Chapter15Tests.cpp`:** one expected picture call now includes `drawn`.
- **`CanvasDrawTests.cpp`:** its green test picture is now 16×8, the shape of its 64×32 box. It therefore fills the box whether the real canvas stretches or fits, so it passes now and after the builder's change.

**What I chose that the brief didn't say**

- **Where a fitted picture sits:** centred across, standing on the box's bottom edge, so cut-out figures stay on the floor. Fitted sizes round down, and any odd unit goes to the right.
- **Missing pictures:** they fill the whole box, because the canvas doesn't know their shape.
- **A picture given by name only:** on the recording canvas it still fills its box, so older tests are unchanged.
- **Mended cards:** they show their base card's picture. If two cards share a mended form, it shows the first by id.
- **Caves:** the flooded middle uses `caves/middle`, and the boss fight always uses `caves/boss`.
- **"Background", by pixels:** cut out means clear corners and at least one fully opaque pixel on the bottom row. Painted means no pixel below full opacity.
- **Pixels are checked in the canvas harness:** CMake can't unpack a PNG's pixels and `tests.exe` may not use SDL, so the pixel checks live in `canvas_tests`. The CMake check covers names, sizes and whether a cut-out picture can be transparent.

**What I left for the builder**

- The four functions in `Pictures.cpp`.
- Make the real canvas fit pictures in `SdlPictures.cpp`, which still stretches them.
- Give the card table and enemy rows boxes of each picture's shape. Today a card's picture box is about 136×54, so a fitted 4:3 picture will draw only 72 wide.
- Draw the caver, the caves behind fights and the title, which no screen draws yet.

**What the contract should settle but couldn't**

- **No harness test of the real canvas's fitting.** It would fail until the builder fixes `SdlPictures.cpp`, and a contract job must keep `canvas_tests` passing. The builder should add one.
- **The pixel test isn't hash-locked.** `CanvasPictureFileTests.cpp` sits in `tests/canvas`, outside the contract check, so nothing stops it being edited. You may want the contract check to cover it.
- **Pictures for later chapters.** The design's finds, map, frames and status icons have no paintings or orders yet, so the list holds only what's painted.

Your old note in `AGENTS.md` that the pictures folder "has none yet" is replaced.
