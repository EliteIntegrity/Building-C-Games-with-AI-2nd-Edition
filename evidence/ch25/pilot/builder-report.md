# The Builder's Report, Chapter 25

27 November 2026. A fresh builder, from `brief.md`, on `pilot`. The harness's counters at its hand-back stood at 262 tool uses, 488,102 tokens and 3,186,049 ms, about 53 minutes. Its check logs, its browser pictures, the record's evidence and its scripts are in `browser`. What it said, word for word:

---

`.\check.ps1` passed on all four presets: "check.ps1 passed: every preset built, and every check passed in each: windows-debug, windows-release, windows-asan, web." It took 11.3 minutes with the presets built before. I also ran it from a fresh PowerShell with no Emscripten set up and `WICKDOWN_EMSDK` naming an empty folder. It said "the web was left out, since there's no Emscripten in …\no-emsdk, as …\no-emsdk\upstream\emscripten\emcc.exe", passed the three Windows presets, and exited with 0. Nothing is staged or committed, no contract file changed, and all five golden hashes are byte-for-byte as before.

**Counts: Windows and Node are identical, down to the assertion counts**

| Program | Windows (windows-debug) | Node (web) |
|---|---|---|
| `tests` | 680 of 680 cases | 680 of 680 |
| `book_tests` | 194 of 194, 4 skipped as already marked | the same |
| `canvas_tests` | 28 of 28 | 28 of 28 |

Before the fixes, Node gave `tests` 679 of 680 (the saves test's `remove`). `canvas_tests` gave 27 of 28 (the measuring case), and 23 of 28 in a fresh build folder, where the four `SDL_CreateDirectory` cases also failed.

**What I changed, each after seeing the failure that needed it**
- **The two checks:** I wrote `tests/CheckSameOrder.cmake` and `tests/CheckNoDecoder.cmake`. CTest runs `same_order` in every preset and `no_decoder` on the page in the web preset. The same-order check first reported only `src/rules/Map.cpp:113 has std::sort`, so `Map.cpp` now uses `std::stable_sort`.
- **The runner check:** it now fails a records folder with no run saved in a browser.
- **Assets in the web build:** the two sides of the assets are now separate libraries (`src/platform/CMakeLists.txt`). The page alone gets the browser's side (`Page.cmake`); `tests`, `book_tests` and `canvas_tests` get Windows'.
- **Tests in Node:** CTest runs `tests` and `canvas_tests` there now. The saves test uses `remove_all`. The harness tests make their folders through a new `madeFolder()` helper in `CanvasHelpers`.
- **Fonts:** in `Fonts.cpp`, the fonts the canvas measures with are now lightly hinted, like the drawing fonts. That passed on both builds.
- **Switches:** I took `-Wno-error=switch` out of `CMakeLists.txt`, and the web build stopped at exactly the four switches. They now name every value, so nothing plays differently.
- **Escape:** `TitleScreen::escape()` no longer lights the lamp. `Page.html` also no longer starts its audio at Escape: before that change, Escape left a suspended AudioContext behind.
- **Hash log:** `RunGameSaves.cpp` logs "Saved the run, with the hash <h>" after each save that's kept.
- **The record:** `tests/records/browser-2427993167.txt` and `.hash`.
- **Documents:** `AGENTS.md` is still at 200 lines. It gained the new checks and `docs/SAME.md` in the contract list; to make room I took out "from Chapter N" markers and reworded, and no rule was dropped. I also updated `HANDOFF.md` (100 lines), `ARCHITECTURE.md`, `DECISIONS.md` (a builder's entry), the three READMEs, and `WEB-CHANGES.md` (a "What it became" line for entries 4 to 7). The map is written again. Nothing new needed writing up in `WEB-CHANGES.md`.

**What the browser showed (headless Edge 158, muted, page served on 127.0.0.1)**
- **Escape:** two Escapes as the first keys left the title in the Dark, with no audio context and the browser reporting no user input. The click after them lit the title, and the audio was "running".
- **Bad data:**
  - With `"startingHealth": "fifty"` planted in tuning.json, the page listed "tuning.json: "startingHealth" must be a whole number from 1 to 999, not "fifty"".
  - With enemies.json cut short, it listed "enemies.json: isn't valid JSON: reading stopped at line 495".
  - In both pages, frames kept advancing through an Escape, a key and a click, and nothing was thrown.
- **The run:** seed 2427993167, through three fights, a discovery and a camp, 40 saves, each with its hash in the console. The last hash was ad7c2d4c15509e5f. The Windows runner and the web's runner in Node both replay the save to that hash, and the runner check passes with it in all four presets.

**For you to decide**
1. In a browser, the data-problems screen still says "Escape closes it" and "start the game again", where Escape closes nothing. I'd suggest browser wording such as "reload the page". Yes or no?
2. At exactly one pixel a unit, such as a 1280×720 window on Windows, text is now drawn with the lightly hinted fonts. The change is slight but visible, so it's worth a look in your next playtest.
3. Still open from the contract writer: the order Visual C++ and Clang evaluate function arguments in, and `size_t`'s size, are guarded only by the golden records. The browser's hash is checked in a real browser only this once. Nothing on Windows checks the switch rule.
4. A small existing bug in `CheckRunner.cmake`, which I left alone: its "no run's record" message prints as two lines.

Everything is in `<scratchpad>\ch25-evidence`:
- `check-full.txt` and `check-no-emsdk.txt`: the two check runs
- `ctest\`: the first, failing web run, and an early Windows Debug CTest run
- `escape\`: the Escape log and pictures, with `escape-before-page-change\` beside it
- `bad\`: the bad-data pictures and logs, with the planted files under `page-bad\data` and `page-cut\data`
- `run\`: 25 pictures, `monitor.log` with the 40 console hashes, and the save as taken
- `tools\`: the copied Chapter 24 scripts, plus my `escape.mjs`, `bad.mjs`, `play.mjs` and `takesave.mjs`

The local servers and Edge are stopped.
