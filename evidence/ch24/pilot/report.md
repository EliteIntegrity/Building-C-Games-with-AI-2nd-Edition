# The Web Builder's Report, Chapter 24

27 November 2026. A fresh builder, from `brief.md`, in `pilot-web` on the branch `web`, while the shared builder worked on `pilot`, with the lead's message mid-job to merge the shared changes. The harness's counters: 345 tool uses, about 68 minutes and 573,202 tokens. Its pictures, logs and scripts from headless Edge are in `browser`. What it said, word for word:

---

**`.\check.ps1` passed** on all four presets: windows-debug, windows-release, windows-asan and web. It took 11 minutes, and I ran it a second time after my last changes. In each preset CTest reported "100% tests passed, 0 tests failed out of 14". The web preset was built and checked with Emscripten from `C:\_tools\emsdk`, which the script set up itself. The contract check passes, and every Chapter 24 contract test passes, now that `pilot` is merged.

The only commit is the merge of `pilot` (cb629a1) into `web`, as `3c17348`, with no AI trailer. Everything else is uncommitted for your review.

## What I changed
- **Presets and the one command:** `CMakePresets.json` has `web` presets, listed only when `EMSDK` is set. `check.ps1` sets Emscripten up from `.emscripten` without running emsdk_env.bat, builds web after the Windows presets, says plainly when the web is left out, and fails if it finds Emscripten but no web preset.
- **Build files:** the web-only branches are in the top `CMakeLists.txt` (SDL ports, read-only cache for every compile and link, `-Werror`), `src/game`, `src/sound` (SDL3_mixer keeps its own warnings), `src/platform` and `tests`. CTest's web preset runs `book_tests` and the runner check in Node, the `download` check and a new `web_pictures` check, plus every existing check. `tests` and `canvas_tests` are built for Node but not run by CTest.
- **Platform, browser side:**
  - New files: `BrowserAssets.cpp` (used on the web in place of `Assets.cpp`), `BrowserPage.h/.cpp`, `Page.html`, `Page.cmake` and `MakePage.cmake`.
  - Changed by `__EMSCRIPTEN__` or `inBrowser()`: `Browser.cpp`, `Saves.cpp` (local storage under `wickdown/run.txt` and `wickdown/settings.txt`), `MainCallbacks.cpp` (`SDL_EVENT_QUIT` doesn't end the page) and `Window.cpp` (drawn at the screen's own pixels).
- **Scripts and copies:**
  - `tests/CheckDownload.cmake` is the real measuring script.
  - `tests/MakeWebPictures.py` (Pillow) and `tests/CheckWebPictures.cmake` make and check the copies.
  - `assets/web/pictures` holds 103 WebP copies, 4,276,310 bytes, against 162,267,577 delivered.
- **Docs:**
  - Updated: the platform README, `Saves.h`'s comment, the map, the handover and DECISIONS.
  - `AGENTS.md` has the web commands. To stay within 200 lines I cut the line that a failing AddressSanitizer program fails its CTest test, and the 7-minute breakdown of check time.
  - `.gitattributes` now marks `*.webp` and `*.jpg` as binary.

## What I measured
**The title's download is 1,490,948 bytes, of at most 15,728,640**, by the measuring script. Measured file by file at gzip level 6 (1,498,887 in all by Node's gzip):

| File | Raw | As sent |
|---|---|---|
| Wickdown.wasm | 3,241,946 | 1,243,742 |
| title.webp | 84,678 | 84,678 |
| The two fonts | 175,736 | 110,748 |
| Wickdown.js | 155,472 | 39,962 |
| index.html (carries the file list) | 40,487 | 8,781 |
| The six data files | 85,712 | 10,976 |

- The wasm is 83% of the download: its code section is 2,702,153 bytes raw and its data 528,869. I didn't break the code down by library.
- In Edge, 13 requests and 1,501,342 bytes came before the first frame. Nothing from `later/` was fetched before it. `later/` holds 29,272,788 bytes.
- The first frame came at 353 ms on localhost. At 200 KB/s the progress bar showed 15%, 37%, 61% and 89%, and the title came at 7.65 s.

## What headless, muted Edge 158 showed, from a local server
1. **The title within the limit:** shown by the numbers above.
2. **A run to the boss:** I played a new expedition at 844×390, 3× pixels, with touch emulation. It went through five fights, two traders, a discovery, a cache and a camp to the Last Lamplighter's fight (140/140), with every painting drawn.
   - **The dev screen:** I used it once, in the level 11 fight, to set my health from 10 to 50.
   - **Music:** each place's four layers were fetched only as the hero neared that place, never all at once: title, then upper and middle at the start, deep on reaching level 5, boss on reaching level 9.
   - **Memory:**
     - The page's WebGL textures rose to 12–18 MB in fights and fell to about 1–5 MB about 10 seconds after a fight was left.
     - Edge's GPU and page processes stayed flat at about 150–185 MB and 160–210 MB.
     - The program's own WebAssembly memory can never shrink.
   - **A picture arriving late:** at 40 KB/s the boss fight's pictures were labelled boxes, then appeared one by one.
3. **Save, reload, carry on:** after a reload, Carry On came back to the same map place, with 32/50 health, 25 silver and a 15-card deck. Storage held only `wickdown/run.txt` and `wickdown/settings.txt`.
   - With storage filled to the byte, a choice didn't save: the old save stayed byte for byte, and the screen said "Couldn't save the run".
4. **Sound and full screen:**
   - No audio context existed before the first click. Right after it the context was running at 48 kHz, and every buffer in the next 4 seconds had sound in it (peak RMS 0.086). I couldn't listen, since Edge was muted.
   - Full Screen filled the screen at the first click on it and left at the next. After the browser's own exit, the next click filled it again.
5. **The note to turn:** 390×844 showed only the note, at 1170×2532 pixels. 844×390 showed the title in the Dark. A 500×700 window showed the note, and 1200×700 the title again.
6. **Windows as before:** the Windows compile commands are identical before and after my work in every preset: 282 of 282 before the merge, and 284 of 284 after it. The Windows game starts and runs offscreen.

## Written up in `docs/WEB-CHANGES.md`, not made
- **6. Clang's `-Wswitch`** flags four switches in shared code: two in `rules/Fight.cpp`, one in `screen/EventText.cpp` and one in `screen/table/Timings.h`. Until you decide, the web builds with `-Wno-error=switch`, so the "every warning is an error" rule is unmet for those four only.
- **7. Escape can't start a page's sound.** Browsers don't count Escape as a person's input, so Escape as the first key lights a silent title, and the next click starts the sound. You decide whether to keep Escape or change the contract.

## For Chapter 25, which runs the tests in Node
- **`tests` by hand:** 665 of 668 pass. The three failures are entry 5's kind: two filesystem errors on Windows paths, and the failed-save case.
- **`canvas_tests` by hand:** 19 of 28 pass. One is the text-measuring difference in entry 4. The other eight are picture cases: in Node there's no page, so the browser side treats every asset as ready but gives no picture. Using SDL's PNG reader there would put a decoder into the game's own download, so that needs a decision.
- **Exceptions:** the tests use Emscripten's JS exceptions (`-fexceptions`). WebAssembly exceptions need ports the cache doesn't have.
- **A harmless warning:** CMake 4.3.1 warns about Emscripten shared libraries on every configure.

## Not shown
- A real phone, pinch-zoom, other browsers, and Safari's handling of audio.

The screenshots, the run's network and memory logs, and the scripts are in `%TEMP%\wickdown-web`. The build logs and the compile-command comparisons are in `C:\LCPPBBG\WITH AI\pilot-web\out\web-work`, which git ignores. The server and every Edge window are stopped, and the temporary Edge profiles are deleted.
