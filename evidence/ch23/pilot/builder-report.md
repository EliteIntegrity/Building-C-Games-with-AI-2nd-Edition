# The Builder's Report, Chapter 23

27 November 2026. A fresh builder, from `brief.md`, on `pilot`. The harness's counters: 173 tool uses, about 43 minutes and 413,944 tokens. What it said, word for word:

---

**`.\check.ps1` passed:** "check.ps1 passed: every preset built, and every check passed in each: windows-debug, windows-release, windows-asan." The whole run took 8.8 minutes. After it, I changed only words in `AGENTS.md` and `docs/HANDOFF.md`: the timing, and a little more trimming. I re-ran the docs, contract and length checks by hand, and they pass. Nothing is staged or committed.

One slip: a `git rm --cached` staged the deletion of the stand-ins file. I unstaged it straight away, and the index is clean.

**The contract's tests.** All nine pass, with 656 test cases in all.
- `src/screen/Chapter23StandIns.cpp` is deleted. Its file said it would go with the last stand-in, and the brief said to replace all of it.
- The note to turn a phone is in a new `src/screen/Device.cpp`.
- The title is in a new `src/screen/run/TitleScreen.cpp`, moved out of `EndScreens.cpp`, which would otherwise pass 500 lines.
- `point()` and `leave()` are in each screen's own file.
- No screen now reads for itself that the pointer has gone, or tells a finger's release from a mouse's.
- `CardTable::pointerGone()` became `leave()`.

**Our own tests, written before the code.** They're in `tests/screen/DeviceTests.cpp`, plus a case for `platform::keeps()` in `tests/platform/SavesTests.cpp`. I proved the card table test fails with its change taken out. The other new tests failed against the stand-ins, and the `keeps()` test didn't compile before it. The exception is the long-press tie: both numbers were already 450, so that test passed before the change too.

**The device and the game.**
- `src/platform/Browser.cpp` answers false.
- Both of the game's apps now share a new base, `game::DeviceApp`. It asks `inBrowser()` once, as the game starts, and gives the title its device.
- On Windows, F11 switches full screen.
- The screen that shows gets `leave()` when the mouse leaves the window or a finger lifts after its release. If a tap changed screens, the new screen gets it too.
- The upright note replaces every screen until the window is wide again.
- `RunGame` acts on the title's `Quit`, `FullScreen` and `LightLamp`. Where the sound waits, it now starts the sound only at `LightLamp`.
- `Timings.h`'s long press is now `Pointed::LONG_PRESS_TIME`.

**The platform.**
- The main callbacks tell the app the window's size in pixels, through a new `App::resize()`, both as the window opens and each time it changes.
- In a browser, they never end the program, whatever the app asks.
- A new `Pointer.h` says when the pointer has left, and `switchFullScreen()` is in `Window.h`.

**Saves in a browser.** The game makes only `run.txt` and `settings.txt`: no expedition log and no old run set aside. The dev screen's Save says "A browser keeps no records, so nothing is saved". Practice fights save nothing and their notes don't mention saving. The platform also refuses any other name there. The two names are tied to `game::RUN_SAVE` and `game::SETTINGS_SAVE` by a check when the game is built. `RunGame.cpp` passed 500 lines, so its screen and drawing code moved to `RunGameScreens.cpp`.

**Running the game.** `Wickdown.exe` started offscreen and silent, ran without trouble and logged only SDL's note about Vulkan. Since that shows little, I built a throwaway harness in `out/ch23/try`, which git ignores. It runs the real game through the real callbacks and saves frames; its browser copy answers true to `inBrowser()`.
- **On Windows:** F11 went full screen and back, and Escape on the title closed the game. Pointing lit New Expedition, and the mouse leaving put it out. A finger's tap started a run, which saved `run.txt`.
- **In a browser:** the title opened in the Dark, with no audio until the first click. Escape on the lit title closed nothing.
- **Upright:** a 390 by 844 window showed only the note, in two lines, and a tap on it did nothing.
- **Wide again:** the title came back with nothing lit. The Full Screen button switched full screen both ways.
- **Saves:** that run made only `run.txt` and `settings.txt`.

**Choices for you to check:**
- In the Dark, a release with no press before it lights nothing.
- A press begun in the Dark clicks nothing once the lamp is lit.
- `leave()` also hides the tip of a long press still held, until the pointer moves or presses again.
- The note is drawn on black.
- The Full Screen button sits under the volumes, level with Practice Fights.

All of these are in `docs/DECISIONS.md`.

**Documents.** I updated the READMEs, `docs/DECISIONS.md` and the handover, and wrote the map again.
- `AGENTS.md` is now 197 lines and `docs/HANDOFF.md` 97.
- The handover's first task now says a brief comes first.
- **Timing:** both documents give what I measured. The AddressSanitizer tests took 412 seconds on their own, and 409 inside the check, about 7 minutes. The whole check took 9 minutes with the presets already built.

**For Chapter 24, the browser build:**
- `Browser.cpp` needs the browser's answer.
- In a browser, `run.txt` and `settings.txt` still go through `savesFolder()` and files in `src/platform/Saves.cpp`. They need moving to the page's local storage.
- Whether the note appears depends on SDL sending a pixel-size-changed event when the page resizes or the phone turns. Check that a page that fills the window does send it.
- The sound and the full-screen switch now start inside the handling of the first click. Check that the browser lets audio start and the page go full screen from there.
- The window's close event still ends the program, even in a browser.
