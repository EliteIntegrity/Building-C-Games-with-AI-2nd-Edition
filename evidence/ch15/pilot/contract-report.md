# The Contract Writer's Report, Chapter 15

20 November 2026. A fresh Claude instance (Claude Opus 5.5, as a Claude Code subagent), given the book's game as Chapter 14 left it (`c7c7b61`), read-only access to the two libraries its brief hands over, its standing orders, and the brief in `contract-brief.md`, which it read from that file, word for word. The harness's counters at its hand-back stood at 188 tool uses, 563,854 tokens and 3,548,102 ms, about 59 minutes. What it said, word for word:

---

The Chapter 15 contract is written. Nothing is committed, and `.\check.ps1` passes in full on all three presets.

**Which tests fail, and why:** none do. The only canvas `tests.exe` can build is the recording one, which the brief asked me to write as part of the contract. The code behind the header is the real canvas, and it needs SDL, SDL_ttf and a window, which the tests can't have. So the contract-job sequence finds nothing failing. The test programs stand as before: 386 cases pass (343 old, 43 new), `book_tests.exe` keeps its 4 known expected failures, and no earlier contract file changed (the hash list only gained 11 lines). The new tests add about 2.5 s to the AddressSanitizer run (29.5 s to 32.0 s).

## What I wrote
- **Libraries:** `SDL3_ttf` 3.2.2 and `RobotoMono` copied into `third_party` byte for byte, with their licenses. Light is version 3.000 under Apache 2.0; SemiBold is version 3.001 under the OFL. Neither is in the build yet. SDL3_ttf's README has Windows line endings, which git will store as LF, as it did SDL3's.
- **The contract:** `C:\LCPPBBG\WITH AI\pilot\src\screen\draw\Canvas.h`, holding the five types the brief named (plus a `Point` and a `Weight`) and `Canvas`, an interface with no code behind it. It spells out the wrapping rules every canvas must follow.
- **The recording canvas:** `RecordingCanvas.h` with `.cpp`, `RecordingWrap.cpp` and `CallText.cpp`, in `tests/contracts`. It records each call as made, in order, and has helpers to find calls by kind, text, picture, point or area. It also prints readable failures.
- **The rule checks:** `TextCheck.h/.cpp` holds any canvas's measuring and wrapping to the header's rules, using only that canvas's own widths, so it can be run on the real canvas too. I proved it with a throwaway harness of 19 deliberately broken canvases (`out/ch15/mutants.cpp`, gitignored); it caught every one.
- **Tests:** 43 new cases in `Chapter15Tests.cpp`, `Chapter15WrapTests.cpp`, `Chapter15SpanTests.cpp` and `Chapter15PictureTests.cpp`.
- **Freezing `Canvas.h`:** the contract check now holds it to its hash, and the include check lets the tests include it but nothing else in `screen/draw`. I checked that rule on a scratch tree. I also updated `AGENTS.md`, `ARCHITECTURE.md` and `DECISIONS.md` (two new entries).

## What I chose that the brief didn't say
- **Whole units:** boxes and points are whole game units, so tests compare exactly.
- **Five fixed text sizes:** Tiny, Small, Medium, Large and Huge, with fonts of 15, 20, 25, 35 and 50 units.
- **Recording canvas widths:** each character is 3/5 of its font size wide and a line is 4/3 of it tall. I measured both font files: every character in both weights is 1229/2048 of the size wide, with no kerning. So tests lay text out as the game will.
- **Alignment:** left, center or right; text is always centered top to bottom in its box.
- **Drawing text:** `drawText` draws one line, and text wider than its box spills over rather than being cut off.
- **Wrapping rules:**
  - A line breaks at spaces, holding as many words as fit.
  - The spaces at a break are dropped; spaces between words stay as written.
  - A newline always breaks, and two newlines leave an empty line between.
  - The lines never start or end with an empty line.
  - Text with no words gives no lines.
  - A word too wide for a line starts a new line and is broken between whole characters, at least one per line.
- **Pictures:** named by file path without `.png` (as in `enemies/pale_crawler`) and stretched to fill the box. A missing one is recorded as a picture call marked missing, labeled with its name.
- **The lamplight:** `lightScreen` dims what was drawn before it in the frame, not what's drawn after. A lower Light is never brighter, and values outside 0 to 10 count as 0 or 10.
- **Outlines and lines** take a thickness. Outlines are drawn inside the box.

## Left for the builder
- The real SDL/SDL_ttf canvas and its build target.
- Bringing SDL3_ttf into CMake and copying `SDL3_ttf.dll` next to the game.
- Opening the fonts at the fixed sizes, ideally at the window's real pixel scale so text stays sharp.
- Loading PNG pictures, and the look of the labeled box and the lamplight.
- A compile-time check that 1280 by 720 matches the platform's numbers; the header can't include the platform without pulling in SDL.

## What the contract should settle but couldn't
1. **The real canvas's wrapping is written a second time and no test covers it.** Moving the wrapping into `Canvas` itself would mean code in the header, which the brief ruled out. My recommendation: keep it as is, and make running `TextCheck` on the real canvas, in a harness, part of the builder's job. Yes or no?
2. **Nothing stops a screen from drawing with SDL directly,** since the screen part may include SDL. My recommendation: add a check that screens outside `draw/` never call SDL's drawing or text functions. Yes or no?
3. **Tests can't include a screen whose header pulls in SDL.** The platform's `App.h` includes it. My recommendation: settle this in Chapter 16's contract with a plain pointer event in game units. Yes or no?

Clipping, rounded shapes and tinting or fading a picture aren't in the canvas; adding one later is a change to the frozen header. In `ARCHITECTURE.md` I added Chapter 15 and moved SDL_ttf there. The three-builders-at-once plan for Chapter 16 onward isn't written in yet; that rewrite is yours.

To check it, run `.\check.ps1`, or the contract-job loop in `AGENTS.md`.
