# The Fix Builder's Report on Codex's Part 6 Review of Wickdown

30 November 2026. One builder, from `brief.md`, in `C:\LCPPBBG\WITH AI\pilot`, on `pilot`, at `9da5521`. Partway through, the lead sent it two additions. One said SDL 3.4.4's source had confirmed the notices read from 3.4.2 (`evidence\ch31\sdl-3.4.4-notices.md`). The other said `docs/SHIP.md`'s "Until the builders write them" paragraph stays as it was committed, since it reads as history, as Chapter 31's lead had decided of the same kind of paragraph on `supplies`. It gave the release's scripts to a fork of its own. The lead gave the two OKs it asked for and wrote both lines into `AGENTS.md` itself, within the docs check's 200 lines. The platform may include `windows.h` on Windows for the crash log, and `notices` holds the MIT license's text. Then the docs, length and contract checks passed again. The harness's counters: 261 tool uses, about 97 minutes and 497,116 tokens, not counting its fork. What it said, word for word:

---

All 12 pilot findings are fixed, and `.\check.ps1` passed on the final state: all four presets built and every check passed, the browser check included. `tools\release.ps1` passed twice, the second time on the final code. Nothing is committed.

No run changed: no golden record, batch, View, rules, data or bot file was touched, and no shared header changed. A fork did the release scripts (findings 7 to 9), staying inside `tools/` and `third_party/notices/`. I didn't touch `pilot-polish` or the other copies.

The new tests for findings 2, 5, 6 and 10 fail on the old code: seven new or changed test cases failed when I put the old code back.

**Must fix**
- **1 and 2, the crash log** (`src/platform/Crash.cpp`, new `GameError.h`, `MainCallbacks.cpp`):
  - The log's text is made ready each time the game takes notes.
  - On Windows, a fault on any thread, or `abort()`, only writes that ready text with `CreateFileW` and `WriteFile`, then ends the process with 3. A second thread that crashes meanwhile waits two seconds at most.
  - Uncaught C++ exceptions go through `std::set_terminate` on a path of their own.
  - The log never carries an exception's words: the game's own errors use fixed words, and anything else is "an unexpected error".
  - New CTest `crash` (`tests/CheckCrash.cmake`, windows-debug only) runs copies of the real game in child processes. A real fault ended in under a second with its log and no dialog. An exception with a private path wrote only "an unexpected error". The practice case replays, and the log is renamed byte for byte at the next start.
  - It isn't in ASan, which takes faults for its own report, or in Release, whose copy needs its files beside it; the release check covers Release.
  - A rename that fails now names its file from the program's folder. That covers the crash-log rename and setting an old save aside.
- **3, a save failing as the game closes**: on an ordinary quit, `SDL_AppQuit` calls the new `App::closing()` while the window is still open. The game waits for its saves, and if the run's last save failed it shows SDL's box with Try Again and Leave, in words that name no folder, and logs the failure either way. The logic is in `screen/run/LastSave` and is tested with a held save and an older save in place, for both endings. The real box isn't tested, since it needs a window.

**Should fix**
- **4, the expedition log**: a failed write now shows as a run's does and is retried with the next save. At start, a finished run in `run.txt` that the log lacks is added, through `withFinishedRun()`, which is tested. The retry wiring in the game itself has no test, because tests can't reach `RunGame`.
- **5, targets**: only the hit test changed. A painted figure now takes a click before any slot. The new Unlit-and-four-bats test failed before the fix.
- **6, the runner**:
  - `runner crash` refuses a log whose seed or data line differs from its record's.
  - It now says "The record ends at the last choice made before the error, choice N", or that there was no record.
  - The game notes each choice for the crash log before saving it or updating the Journal. That reordering has no test that fails without it.
- **7, notices**:
  - DirectX's notice is its copyright line plus the MIT text, written out in `third_party/notices/MIT-License.txt`.
  - The Vulkan headers say only Apache-2.0 with their copyright lines, so their notice is those lines plus the full Apache 2.0 text.
  - A separate inventory, `tools/release-inventory.psd1`, is checked against both folders and both copies. A new test, `release_notices`, fails when a notice is removed or emptied.
  - The SDL notices say they were read from 3.4.2 and confirmed against 3.4.4's source, as the lead's record shows.
- **8 and 9, the release check**:
  - Copy and inspection failures now stop the release.
  - The web check fails on a missing file, and on Windows the new `WICKDOWN_LOAD_CHECK` loads everything the game loads after its title.
  - Each has a negative case with one file removed.
  - Three new crash cases: `practice`, a real `fault` and `other`. Each checks exit code 3, the practice case also compares its replay, and the renamed log is checked byte for byte.
  - The players' README names no switch.

**Could fix**
- **10**: the save queue now treats different spellings of one folder as the same file. Tested.
- **11**: a test draws an additive glow and a covering glow on one canvas, in the builder's `CanvasLookTests.cpp`.
- **12**: no contract test holds the practice save to every choice, so `docs/PLATFORM.md` now follows the code: saved once the fight is over.
- As you decided, `docs/SHIP.md` keeps its "Until the builders write them" paragraph. It reads as history, and every contract keeps the words it was committed with. I had already changed it, so I put it back word for word and rewrote its hash.

**Contract files changed:**
- `docs/SHIP.md`: only sentences made untrue. The error line is now fixed words, `runner crash` has its new line and refuses mismatched logs, and "Neither variable" became "No variable", with one sentence on the new switches.
- `docs/PLATFORM.md`: the practice save.
- `AGENTS.md`: the line from finding 11 only.
- `tests/contracts/Chapter30ShipTests.cpp`: for the runner's new line.
- `tests/contracts.sha256`: only those three hashes changed.

**Needs your OK, not done:**
- **`windows.h` in the platform.** Your decision on finding 1 needs Windows' own calls, so `tests/CheckIncludes.cmake` now lets the platform include it. `AGENTS.md`'s table still says "platform: SDL, and in its browser side only, Emscripten's own headers". I'd add: "and from Part 6's review, on Windows, Windows' own `windows.h`, for the crash log".
- **The notices folder line.** `AGENTS.md`'s `third_party` line should mention `notices/MIT-License.txt`.

**Left over, and where I'd push back on the report:**
- `CreateFileW` borrows the process heap internally to convert the path. A fault that corrupted that heap could still stop the write; nothing on our side allocates or locks.
- One point the report missed: the old `std::signal` handlers for SIGSEGV, SIGILL and SIGFPE are per-thread in MSVC's runtime. A fault on the save thread was never caught at all; the new filter covers every thread.
- Finding 2's idea of structured fields in the log is replaced by your fixed-words decision.

The documents are up to date (READMEs, `docs/DECISIONS.md`, `docs/ARCHITECTURE.md`, `docs/HANDOFF.md`, the map). `out/release` now holds a release made from these uncommitted fixes.
