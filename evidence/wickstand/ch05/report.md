# Wickstand's Skeleton, Chapter 5

19 November 2026. A fresh Claude instance (Claude Opus 5.5, as a Claude Code subagent), given Wickstand's folder on `main` with the architecture committed as `25a3d08`, its standing orders, and the brief in `brief.md`, word for word. There was no contract: the skeleton has no rules yet for one to pin, so it was built straight from the architecture, with the tests the architecture asks for. The harness's counters at its hand-back stood at 149 tool uses, 464,404 tokens and 2,941,488 ms, about 49 minutes. What it said, word for word:

---

The skeleton is built on `main`, following the architecture and decisions. Both presets build from scratch with no warnings under `/W4 /WX`, and CTest passes in both: 46 test cases, 74,616 checks. Nothing is staged or committed.

**How to run the game.** In Visual Studio, open the folder, pick "Windows Debug" from the configurations at the top, choose `Wickstand.exe` as the startup item, and press F5. From PowerShell, in the wickstand folder:

```powershell
$vs = "C:\Program Files\Microsoft Visual Studio\18\Community"
Import-Module "$vs\Common7\Tools\Microsoft.VisualStudio.DevShell.dll"
Enter-VsDevShell -VsInstallPath $vs -SkipAutomaticLocation -Arch amd64
cmake --preset windows-debug
cmake --build --preset windows-debug
ctest --preset windows-debug
.\out\build\windows-debug\Wickstand.exe
```

The `cmake --preset` line is only needed the first time. For the optimized build, use `windows-release` in place of `windows-debug`. The window opens at 1280 by 720 and can be resized. It shows "0:00" and "Press any key to light your lamp". After a key, the lamp takes 1.1 seconds, then the clock counts up, and it stops at 10:00. Esc quits and F11 or Alt+Enter fills the screen.

**What's in place**
- **Seven parts:** each is a static library in its own folder under `src`. Only `app` and `look` link SDL. To prove it, I briefly put an SDL include in `sound`, the build refused it, and I removed it.
- **base:** vectors, angles, easing, noise, and the PCG32 random numbers with a stream per use. Its own sine, cosine, arctangent and exponential use plain arithmetic and square roots, and stay within one float of `<cmath>`. The tests pin their answers bit for bit, as saved from this Windows build, and the Release build gives the same bits as Debug. The random numbers match PCG32's own published numbers for seed 42, stream 54.
- **Rules:** a run made from a seed, with fixed steps of 1/120 second. Its record holds the version, the seed and every call. The record can be written as text, read back and replayed, and replays to the same fingerprint. The offer and the cards come with step 2.
- **Flow:** it runs the steps that are due from real time, the same at any frame rate. The view fits the window in whole steps between black bars. I captured frames offscreen at three window sizes and the view sat correctly in each.
- **Tests:** CTest runs the doctest program, the border check, and the same check on 23 planted faults, so we know it still catches them. One test runs the real program under the offscreen and dummy drivers, so it never shows a window. I also ran `Wickstand.exe` itself that way for a few seconds per build, then stopped it; none is left running.
- **Docs:** I updated `AGENTS.md` with presets, include paths, the math rule and a doctest quirk, and added small additions to `docs/ARCHITECTURE.md`. `src/main.cpp` moved to `src/app/main.cpp`, as the standing orders asked, so git shows a delete and a new file. I left the old `build` folder alone, since the bot will borrow from `build/design-check/bot.cpp`.

**Decisions for you**
1. **Quarter-second cap.** I made a frame run at most a quarter second of steps. Without it, a breakpoint or a window drag would make the run lurch ahead to catch up. I added a sentence on it to the architecture. I recommend keeping it, and recording it as decision 12 — yes or no?
2. **Whole steps only.** I followed the brief: the view only shrinks by a fraction when the window is smaller than the view itself. The prototype used a fractional scale when a whole step left more than 15% unused, so a 1600 by 900 window now shows 2× with bars instead of filling at 2.5×. I recommend keeping whole steps — yes or no?

**Smaller points**
- Esc quits from anywhere for now, since there's no pause screen yet.
- I added a "lamp lit" event, the only one besides the win, and put it in the architecture's list.
- The border check is a little stricter than the architecture said. It also covers `base`, blocks std's random numbers, unordered containers and clocks, and needs includes written with the part's folder, as in `"rules/run.h"`. The doc now says so.
- The non-Windows compiler flags (`-Wall -Wextra -Werror -ffp-contract=off`) are set but won't be tried until the browser build.
- Under the offscreen driver the game skips vsync, so it runs flat out on one core. That only affects tests and tools.
- SDL prints one harmless Vulkan line when the program test starts.

The main files are in `C:\LCPPBBG\WITH AI\wickstand`: `CMakeLists.txt`, `CMakePresets.json`, `src\`, `tests\borders.cmake` and `tests\base_tests.cpp`.
