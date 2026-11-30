# The Contract Writer's Report, Chapter 24

27 November 2026. A fresh contract writer, from `contract-brief.md`, on `pilot`. The harness's counters at its hand-back stood at 142 tool uses, 416,999 tokens and 1,926,784 ms, about 32 minutes. What it said, word for word:

---

`.\check.ps1` failed at the windows-debug preset's tests, as a contract job is expected to. Its words were: "check.ps1 FAILED: the windows-debug preset failed, as shown above, and nothing after it was run." CTest passed 13 of its 14 tests. The one failure was `tests`, where 656 of 665 cases pass and the 9 that fail are the new Chapter 24 cases. I also ran the contract-job check from `AGENTS.md`: all three Windows presets build, every check except the two test programs passes in each, and `book_tests` passes. Nothing is staged or committed.

**Which tests fail, and why**
- **"Every picture has one copy…" and "Nothing is among the browser's copies…"**: the smaller copies of the pictures don't exist yet.
- **The 7 "The download check…" cases**: `tests/CheckDownload.cmake` is a stand-in that only says it's Chapter 24's to write.

**What I wrote**
- **`docs/WEB.md`**, the rules, now held to its hash as part of the contract. It covers how the build is made, the page, what the page carries, the saves, the first click and full screen, the window's size, closing, what belongs to the web, and what the build is judged by. For each thing only a browser can show, it says how it will be shown.
- **`tests/contracts/Chapter24Tests.cpp`**, with `Chapter24Helpers.h/.cpp`: 9 cases.
  - 2 check the picture copies: one per picture, in PNG, WebP or JPEG, at its size, keeping or lacking transparency as its picture does, and nothing else in the folder.
  - 7 run the measuring script on small pages they make: a page exactly at its limit, one a byte over, a file that shrinks when compressed, the `later` folder, files at any depth, the 15 MB default, and folders that aren't pages.
- **Smaller files:** the stand-in `tests/CheckDownload.cmake`, and `docs/WEB-CHANGES.md` (empty for now), where the builder writes up changes it needs outside the web's files.
- **Other edits:**
  - `tests/CMakeLists.txt` lists the new files.
  - `CheckContracts.cmake` adds `WEB.md` to the contract, and the hash list is rewritten with 145 files.
  - One line in `docs/DOCS.md`, a contract file.
  - Small updates to `AGENTS.md` (199 lines, under the 200 limit), `ARCHITECTURE.md`, `DECISIONS.md` and `HANDOFF.md` (99 lines).
  - The map is written again.

**How I proved the tests**
- **Measuring cases:** with a throwaway real script, all 9 cases pass. Each of 11 planted mistakes in the script fails its case. The 7 cases also pass in Node, in a scratch Emscripten build.
- **Copy cases:** with 103 throwaway copies made by Python and Pillow, both cases pass, and each of 13 planted mistakes fails a case. One plant (a painted card saved with alpha) wasn't caught: WebP drops a fully opaque alpha channel, so the file had none. Planted again with one transparent pixel, it was caught. The copies and the stand-in were put back as they were.

**What I chose that the brief didn't say**
- **A megabyte is 1,048,576 bytes.** That's how `PLATFORM.md`'s "about 155 MB" is counted, so 15 MB is 15,728,640 bytes.
- **What the title needs:** everything in `out/build/web/Wickdown` except its top-level `later` folder. Each file counts at the smaller of its gzip size and its own size.
- **The script:** I fixed its words, its `PAGE` and `MOST` options, and its exit codes. In the web preset it runs as a CTest check named `download`.
- **The picture copies:**
  - They go in `assets/web/pictures`, in PNG, WebP or JPEG.
  - Each is half its picture's size, except the title and the caves, which are 1280×720, the game's own size.
  - Each must keep or lack transparency as its picture does.
  - A check makes them again and compares them byte for byte.
- **Saves:** the keys are `wickdown/run.txt` and `wickdown/settings.txt`, and `savesFolder()` gives `wickdown` in a browser. This keeps them apart from the sister game on the same site.
- **The one command:** `.\check.ps1` fails if it can't find Emscripten, rather than quietly leaving the web out.
- **Warnings:** the web build uses `-Werror` with only Clang's default warnings. With Clang's `-Wall`, there are `-Wswitch` warnings in `rules/Fight.cpp`, `screen/EventText.cpp` and `table/Timings.h`. With `-Wextra`, there are 2,470 missing-field-initializer warnings, many from `Choice.h`.
- **Only the platform may compile web-only code,** for its browser side. This loosens `PLATFORM.md`'s "nothing else tests what it's built for" a little, because local storage needs Emscripten's own functions. Please check you agree.
- **Closing:** in a browser, the window's close event doesn't end the program.
- **Music:** a place's music is fetched no sooner than the place before it.

**What I left for the builder:** the `web` preset and the CMake branches for it, the web steps in `check.ps1`, the page and its progress display, the measuring script, the copies and their script, and the platform's browser side (`inBrowser()` answering true, local storage, resizing, the first click, full screen, closing). Also allowing Emscripten's headers in the include check, getting the programs running in Node, and every demonstration in a browser.

**What the contract should settle but couldn't, since the shared code is taken as it is.** My scratch Emscripten build of the four test programs found these:
1. **Music by place can't be met.** `MixerSound` opens every music file when it's made, which in a browser is the first click. Any file not there yet stays silent for the whole session. This needs a change in the sound part.
2. **Letting pictures go can't be met.** `SdlCanvas` keeps every picture it has drawn, and a picture missing the first time it's drawn stays missing. Pictures that arrive later need the same drawing-layer change.
3. **WebP or JPEG copies need a change.** The canvas reads only PNG. My trial WebP set came to 6.0 MB for all 103 pictures, against 155 MB for the originals.
4. **`canvas_tests` in Node fail 4 of 23 cases.** Emscripten's SDL_ttf measures some text a few units off the rules, such as 444 against 441. `WEB.md` requires the same results as Windows, so this will come to you as a write-up.
5. **`tests` in Node pass 653 of 656.** The 3 failures are file-system calls ("in remove: Operation not permitted"), probably fixable in the web's own settings. The runner replays `first_fight` to its Windows hash, and `book_tests` matches Windows exactly.

The scratch builds are in the scratchpad's `web24` and `web24-proof` folders. I first extracted the copy into the existing `proto` folder by mistake and then moved my files out. That folder's own files are untouched, but any top-level files of mine with the same names, such as a `CMakeLists.txt`, would have overwritten its own. Since it appeared to be built by hand with cl, it probably had none.

Files are in C:\LCPPBBG\WITH AI\pilot:
- docs\WEB.md
- docs\WEB-CHANGES.md
- tests\contracts\Chapter24Tests.cpp
- tests\contracts\Chapter24Helpers.h
- tests\contracts\Chapter24Helpers.cpp
- tests\CheckDownload.cmake
