# The Contract Writer's Report, Chapter 23

27 November 2026. A fresh contract writer, from `contract-brief.md`, on `pilot`. The harness's counters at its hand-back stood at 158 tool uses, 452,921 tokens and 2,148,396 ms, about 36 minutes. What it said, word for word:

---

## Chapter 23 contract: the browser's platform layer, written and not committed

**What `.\check.ps1` said:** it failed, exited 1, and stopped at the first preset, as a new contract's run does. Its last line was "check.ps1 FAILED: the windows-debug preset failed, as shown above, and nothing after it was run." In that preset, 13 of the 14 CTest entries passed. The only failure was `tests`: 645 of 651 test cases passed, and the 6 that failed are all Chapter 23's (30 assertions).

I also ran the contract job's own check from `AGENTS.md` on all three presets (debug, release, AddressSanitizer). Each builds with `/W4 /WX`, and all 12 checks pass in each, skipping the two test programs. `book_tests.exe` passes, with its expected failures failing as they're marked.

### Which tests fail, and why
Six of the nine tests in `tests/contracts/Chapter23Tests.cpp` fail, because nothing does the work behind the new declarations yet:
- **The title:** Escape doesn't quit on Windows; the browser title isn't dark and has no "Click to light the lamp"; the first click or key doesn't light the lamp; there's no Full Screen button.
- **The phone note:** it never shows and draws nothing.
- **The pointer leaving:** `point()` lights nothing and `leave()` puts nothing away.

Three pass now because they describe what already works: the Device's values, a tap doing what a click does, and a long press explaining what pointing explains.

To prove the tests, I put throwaway code behind the declarations and all nine passed. I then planted 13 mistakes, and each was caught by the test meant for it. Everything throwaway is removed.

### What I wrote
- **`docs/PLATFORM.md`:** the rules for both sides. It covers who knows where the game runs, the saves, quitting, full screen, the sound, the phone held upright, the pointer, the size, and the 15 MB download.
- **`src/platform/Browser.h`:** `platform::inBrowser()`, declared only, since nothing calls it yet.
- **`src/screen/Device.h`:** `screen::Device` with the four fields from the brief, the Windows and browser values, the words the screens draw, the phone note, and `screen::Pointed`, a base every screen now has, which carries `leave()`.
- **The screens' headers:** the title, the button screens, the card table, the fight screen and the four debug screens now derive from `Pointed`. The title and button screens gain `point()`, the title gains `escape()` and `key()`, and the run screens' answers gain `Quit`, `FullScreen` and `LightLamp`.
- **Placeholders:** they do nothing and live in one file, `src/screen/Chapter23StandIns.cpp`, for the builder to replace.
- **The tests:** in `Chapter23Tests.cpp`, with helpers in `Chapter23Helpers.h`/`.cpp`, since one file would have passed 500 lines.
- **The three repairs, each shown failing first:**
  - The drawing and picture checks now make their folder absolute. Before, given `.`, they checked nothing: no screens, no pictures.
  - The pixel test of the pictures is now in the contract's hash list. Before, I weakened it and the contract check still passed; now the same change fails it.
- **The include check:** now enforces that only the platform and the game may include `Browser.h`. I proved it with planted includes.
- **Documents updated:** `AGENTS.md` (still 200 lines), `ARCHITECTURE.md`, `DECISIONS.md` (three entries), `DOCS.md`, `HANDOFF.md` (100 lines), the platform and screen READMEs, the map, and the hash list. The hash list holds 141 files now, written for your review.

### What I chose that the brief didn't say
- **F11 on Windows.** For `fullScreenKey` to be true on Windows there has to be a key, so I made it F11. That's the one thing Windows gains, which bends "Windows must play exactly as it does now". Say if you'd rather Windows get no key yet.
- **Escape on the title moved into the title.** The game used to handle it, but tests can't reach the game, so the title now answers Escape and keys itself.
- **The "opening"** is the title lit at once, with its music fading in as it does on Windows. The click that lights the lamp plays no sound, and while waiting the title shows no buttons.
- **`leave()` ends no press.** So a finger's tap still clicks, since its release comes just before it lifts.
- **The long-press time is `Pointed::LONG_PRESS_TIME`.** I first named it `LONG_PRESS`, but as a base of the card table that silently hid the table's own `LONG_PRESS` in `Timings.h`. A planted change there went unnoticed until I renamed it.
- **The saves.** A browser keeps only `run.txt` and `settings.txt`, in the page's local storage. In a browser the game skips the log, the set-aside old run and the practice and dev records, and the dev screen's Save says a browser keeps no records.
- **A browser never quits,** so the data problem list's Escape does nothing there either.
- **The pointer is one finger at a time,** and the page's own pinch and double-tap zoom is off.

### Left for the builder
- Everything in `Chapter23StandIns.cpp`, and the real `inBrowser()`.
- In the game:
  - set the title's device as it starts;
  - act on `Quit`, `FullScreen` and `LightLamp`, starting the sound only on `LightLamp`;
  - add F11;
  - call `leave()` when the mouse leaves the window, a finger lifts, or the phone turns upright;
  - send pointer moves to `point()`;
  - show the phone note while upright and hold back all events from the screens;
  - make only the browser's two saves there.
- Tie `Timings.h`'s `LONG_PRESS` to `Pointed::LONG_PRESS_TIME`.
- Chapter 24 owns the local-storage saves, the page fitting and zoom, and the download limit.

### What the contract couldn't settle
- A browser can't reliably tell a phone from a computer, so a narrow desktop browser window will also say "Turn your phone on its side".
- The note is drawn in the 1280 by 720 game area with bars, so on an upright phone it's small, about 15 px. The canvas has no portrait mode.
- The pictures come to 155 MB as delivered, so they can't all load before the title. Whether Chapter 24 loads them per fight or makes smaller copies is its call.
- No test can reach what the game and the platform do. That part can only be checked by hand in a browser.
- The browser keeps some keys for itself: Escape leaves full screen, and F1, which opens the dev screen, may open the browser's help.
- Four other checks have the same `.` fault I repaired in two: length, whole numbers and views fail, and the include check passes after checking 0 files. Each needs the same one-line fix. I left them, since the brief named two; say yes and I'll add them.

I didn't stop for the handover's explain-back first task, since the brief was the job.

Files are in `C:\LCPPBBG\WITH AI\pilot`:
- `docs\PLATFORM.md`
- `src\platform\Browser.h`
- `src\screen\Device.h`
- `src\screen\Chapter23StandIns.cpp`
- `tests\contracts\Chapter23Tests.cpp`
- `tests\contracts\Chapter23Helpers.h`
- `tests\contracts\Chapter23Helpers.cpp`
