# The Builder's Report, Chapter 15

20 November 2026. A fresh Claude instance (Claude Opus 5.5, as a Claude Code subagent), given the book's game with Chapter 15's contract committed as `fbd1069`, its standing orders, and the brief in `brief.md`, which it read from that file, word for word: the first build's brief, with the contract writer's two suggestions added. The harness's counters at its hand-back stood at 316 tool uses, 745,368 tokens and 3,479,120 ms, about 58 minutes. What it said, word for word:

---

I've built all three parts of the brief, and `.\check.ps1` passes in all three presets (debug, release and asan, 10 of 10 tests and checks in each). I committed nothing, and no contract file, shared header or `tests/contracts.sha256` changed.

**The drawing layer** (`C:\LCPPBBG\WITH AI\pilot\src\screen\draw\`)
- `SdlCanvas` is the real canvas behind `Canvas.h`. It draws boxes, lines and pictures in game units with SDL, and text in Roboto Mono with SDL3_ttf. A picture comes from a PNG in `assets/pictures`, which doesn't exist yet, so every picture is drawn as a labeled box.
- The lamplight is a black layer over everything drawn before it. It leaves the screen as it was at Light 10, dims it at lower Light and closes in from the edges, to near black at the corners in the Dark.
- The wrapping is written fresh in `TextWrap.cpp`. Roboto Mono's character widths turn out to match the recording canvas's exactly (3/5 of the size); line heights are within one unit of it.
- The harness is a separate program, `canvas_tests.exe`, in `tests\canvas\`. It runs the contract's three text checks on the real canvas, draws with no window, and reads back what was drawn, the lamplight at every Light included. To prove it bites, I broke the wrapping and the lamplight on purpose: it failed both times, and I put them back.
- `runtime_dlls` copies `SDL3.dll` and `SDL3_ttf.dll` once, for the game and the harness.

**The screen part** (`C:\LCPPBBG\WITH AI\pilot\src\screen\`)
- The game's debug screens moved into `debug\` (namespace `screen::debug`) and draw only through a Canvas. The fight screen now shows the lamplight on the cave behind it, while its numbers, cards and buttons stay readable.
- `run\` and `table\` (namespaces `screen::run` and `screen::table`) are empty folders, each with its own file list. `tests\screen\run` and `tests\screen\table` do the same for their tests, so the two builders never edit the same file.
- The new drawing check, `tests\CheckDrawing.cmake`, fails on any SDL drawing or SDL_ttf call in the screens (outside `draw`), the game program or the sound. It caught a probe file I planted.
- The game program now only wires things together. It keeps the fight, makes the choices the screens ask for, starts fights and saves them.

**A screen tested with no window**
- `tests\screen\FightScreenTests.cpp` has 9 tests. It draws the fight screen on the recording canvas and checks the enemy boxes, the intention parts, what the Dark hides, the lamplight's order, the cards and the buttons, and what clicks ask for.

**Decisions for you:**
1. **Enemy names are now in two places.** The screens may only include the rules' shared headers, so I gave them their own copy, `screen::enemyName()`, the same as `rules::enemyName()`. The rules' copy is now used only by its test, which checks the two agree. I recommend letting me delete the rules' copy, since naming is the screens' job. Instead, you could make `rules/EnemyName.h` a shared header and I'd remove the screens' copy. Yes to deleting?
2. **I changed what parts may include, beyond the letter of the brief.** The tests may now include the screens, and `tests/canvas` is a part of its own that may use the real canvas and SDL. I updated `AGENTS.md`, `docs/ARCHITECTURE.md` and the include check to match. I also moved the comment stripper the whole-numbers check used into `tests/CodeOnly.cmake`, so the drawing check can share it; it behaves exactly as before. Please look at those as standing-order changes.
3. **Other rules headers the screens can't include:** the game now hands them what those gave: the choice-of-fight options (built in `src/game/FightOffer.cpp`), the line saying how a fight began, and `rules::eventLine()` for the dev screen.

**Known limits:**
- Text is drawn at game size, so it looks soft when the window is enlarged. Sharper text at bigger sizes can come later.
- The larger font means the dev screen's event list shows 24 lines a page instead of 37.
- The old picture harnesses in `out\ch12` and `out\ch14` no longer build.

To check:
- Run `.\check.ps1`.
- Start the game and play a fight.
- For pictures without a window, run `C:\LCPPBBG\WITH AI\pilot\out\ch15-canvas\shots\build\shots.exe`. It saves screens and the lamplight at each Light into `C:\LCPPBBG\WITH AI\pilot\out\ch15-canvas\shots\pictures\`.

I recorded the six decisions in `docs\DECISIONS.md`.
