# The Contract Writer's Report, Chapter 25

27 November 2026. A fresh contract writer, from `contract-brief.md`, on `pilot`. The harness's counters at its hand-back stood at 163 tool uses, 449,537 tokens and 2,652,320 ms, about 44 minutes. What it said, word for word:

---

`.\check.ps1` failed at the windows-debug preset's tests, which is expected for a contract job. Its words were: "check.ps1 FAILED: the windows-debug preset failed, as shown above, and nothing after it was run." CTest passed 12 of its 14 tests; only `tests` and `book_tests` failed. I also ran the contract-job check from `AGENTS.md` on all three Windows presets: each builds, and every check but the two test programs passes. Nothing is staged or committed.

**Which tests fail, and why.** All of them wait for the builder's code:
- **`tests`, 671 of 680 pass.** The 9 that fail:
  - 4 same-order cases and 3 no-decoder cases: those two checks are stand-ins for now.
  - "The runner check fails a records folder with no run saved in a browser": the runner check doesn't look for one yet.
  - The changed Chapter 23 Escape case: the title still lights at Escape.
- **`book_tests`, 193 of 194 pass.** The one failure is the book's Chapter 24 Escape test. I took its mark off now, since it fails until the title changes.

**What I wrote**
- **`docs/SAME.md`, the rules, now part of the contract.** They cover what must be the same, every test in Node, the text, the pictures in Node, the same records, the traps, exceptions, the web's last two needs, the one command, what the builder is judged by, and the tests.
- **The tests:** `tests/contracts/Chapter25Tests.cpp` (no-decoder cases, runner-check cases, bad-data cases), `Chapter25OrderTests.cpp` (same-order cases) and `Chapter25Helpers.h/.cpp`.
- **Stand-ins:** `tests/CheckSameOrder.cmake` and `tests/CheckNoDecoder.cmake`.
- **Contract files changed:**
  - `Chapter20CueTests.cpp` now uses `lexically_relative()`.
  - `CanvasAssetTests.cpp` now makes its folders with `std::filesystem`.
  - `Chapter23Tests.cpp` has the Escape case changed.
  - `PLATFORM.md` has the Escape rule changed.
  - `WEB.md` covers warnings, Node and the assets.
  - `DOCS.md` lists `SAME.md`.
- **Other files:**
  - `CheckContracts.cmake` now includes `SAME.md`, and the hash list is rewritten (153 files).
  - `tests/CMakeLists.txt` has the new files and settings.
  - `WEB-CHANGES.md` has your answers under entries 4 to 7.
  - `AGENTS.md` (still 200 lines), `ARCHITECTURE.md`, `DECISIONS.md` and `HANDOFF.md` (99 lines) are updated, and the map is written again.

**How I proved it, with throwaway code that I then put back**
- **The checks:** throwaway versions of the same-order and no-decoder checks, and a throwaway browser-record rule in the runner check, made all their cases pass. 28 planted mistakes were each caught (16, 8 and 4).
- **Bad data:** two planted throws in content were each caught.
- **Escape:** a throwaway title change made the Chapter 23 case pass, and `book_tests` passed fully with the mark off.
- **On the real project:** the same-order check finds exactly one line, `src/rules/Map.cpp:113 has std::sort`.
- **In Node, through the web preset:**
  - 13 of 14 Chapter 25 cases passed; the one failure was the expected missing-browser-record case. That includes the bad-data case with lists nested 10,000 deep, and Chapter 20's two cases, which now pass there.
  - With the builder's proposed changes as throwaways, `tests` passed 678 of 680 (only the two cases waiting for code failed), and `canvas_tests` passed 28 of 28.
  - Linking the Windows side of the assets into the page made the no-decoder check catch SDL's PNG reader in it.
  - The web build is rebuilt from the real sources.

**What I chose that the brief didn't say**
- **No allowed differences:** every case must pass on Windows and in Node, so the counts are identical.
- **Pictures in Node:** the programs that run there get the Windows side of the assets; only the page gets the browser's side.
- **The no-decoder check, `no_decoder`:** it looks in the page's .wasm for the error messages of SDL's own PNG and BMP readers.
- **The browser's hash:** after every run save, the game logs `Saved the run, with the hash <h>`. The builder then commits `browser-<seed>.txt` and its `.hash` from a real browser run. The runner check must find one.
- **What `same_order` checks:** the rules, the content, the runner and the bot. Besides unordered containers and `std::shuffle`, it fails on the library's distributions and `std::rand`, sorts that aren't stable, heaps, `std::hash`, containers keyed by a pointer, and `using namespace std`. It allows ordered containers keyed by a value, `std::stable_sort` and `std::mt19937`.
- **Exceptions:** the page stays without exception catching. Content in fact never catches anything, because it never lets nlohmann/json throw. That's slightly different from the brief's wording.
- **Switches:** every enum switch without a default names every value; default labels elsewhere stay.
- **Escape on a made-up device:** on a device whose sound waits but which can quit, Escape on the dark title asks to quit.

**What I left for the builder**
- Write the two checks and register them in CTest: `same_order` in every preset, `no_decoder` in the web's.
- Run `tests` and `canvas_tests` under CTest in Node, with the Windows side of the assets linked into those programs.
- Fix the builder's own tests: three canvas tests make their folders with `std::filesystem`, and `SavesTests.cpp` uses `remove_all`.
- Fix the canvas measuring in `Fonts.cpp`. An unhinted measuring font worked in my throwaway, on both platforms.
- Change `Map.cpp` to `stable_sort`, fix the four switches and remove `-Wno-error=switch`.
- Change Escape on the title.
- Add the hash log line and the runner check's rule, then commit a run recorded in a browser.
- Show in a browser that a page with bad data lists its problems.
- `AGENTS.md` is at its 200-line limit, so adding the new checks there means cutting something.

**What the contract should settle but couldn't**
- **stb_image is already in the page.** It comes in through SDL's pixel conversion of camera JPEG frames, which the canvas's conversions link. Removing it would mean changing Emscripten's SDL, so the rule covers only SDL's file readers.
- **Traps a text check can't catch:**
  - Function arguments are evaluated in a different order by Visual C++ and Clang, as in `f(rng.next(), rng.next())`.
  - `size_t` is 64-bit on Windows and 32-bit in WebAssembly.
  - Only the golden records guard against these.
- **The browser's hash is checked in a real browser only once.** On later builds Node stands in for it.
- **No machine check on Windows for the switch rule.** Visual C++ could enforce it with `/w44062`, but I didn't try it on the third-party headers.
- **check.ps1 with Emscripten missing is shown by hand only.** Nothing in CTest runs that path.

Files are in C:\LCPPBBG\WITH AI\pilot:
- docs\SAME.md
- tests\contracts\Chapter25Tests.cpp
- tests\contracts\Chapter25OrderTests.cpp
- tests\contracts\Chapter25Helpers.h
- tests\contracts\Chapter25Helpers.cpp
- tests\CheckSameOrder.cmake
- tests\CheckNoDecoder.cmake
