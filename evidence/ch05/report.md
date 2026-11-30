# The Builder's Report, Chapter 5

A fresh Claude instance (Claude Opus 5.5, as a Claude Code subagent), given only the game's folder on `main`, the standing orders, the documents they point to, and the brief, on 10 November 2026. Before it started, the reader's own step was committed: Chapter 5's contract in `src/rules` and `tests/contracts`, and doctest in `third_party/doctest`. It took 29 minutes, 78 tool uses and about 312,000 tokens. Its report, word for word:

---

I've built the Wickdown skeleton on `main`. Both presets build with no warnings under `/W4 /WX`, all tests pass, and I ran each program to check it. Nothing is committed or staged.

## What I made or changed
Everything is under `C:\LCPPBBG\WITH AI\game`.
- **rules** (`src\rules\Catalog.cpp`, `Fight.cpp`, `CMakeLists.txt`): the code behind the contract. I didn't change any of the five headers, not even their private parts. The library isn't linked to SDL. I tried adding an SDL include there and the build stopped with "Cannot open include file", then I took it out.
- **platform** (`src\platform\App.h`, `Window.h`, `Window.cpp`, `MainCallbacks.cpp`): SDL's four main callbacks instead of a loop. The window is called "Wickdown" and is letterboxed at 1280 by 720, with black bars and the old dark blue-gray game area. Mouse and touch positions are converted to game units.
- **game** (`src\game\main.cpp`, `DebugFight.h`, `DebugFight.cpp`): builds `Wickdown.exe`. It shows the fight in SDL's debug text: the turn, both healths, the last 8 events and an End Turn button that calls `Fight::apply()`. Escape quits.
  - `docs\ARCHITECTURE.md` says `src\main.cpp` moves to `src\game\`, so I moved it. It now holds the game's start instead of a loop. I didn't use `git mv`, so git shows the old file as deleted.
- **runner** (`src\runner\main.cpp`): builds `runner.exe`, a console program. It starts the same fight, ends three turns and prints all 8 events.
- **tests** (`tests\CMakeLists.txt`): builds `tests.exe` from the contract files with doctest. CTest runs it along with the include check (`tests\CheckIncludes.cmake`), which uses only CMake.
- **Build files**: I rewrote `CMakeLists.txt` and added `CMakePresets.json` with `windows-debug` and `windows-release`.
- **AGENTS.md**: I replaced the out-of-date build section and the line saying the include check was still to come.

## How I built and checked it
- **Builds and tests:** both presets build cleanly. On each, CTest passes both entries: the 5 contract test cases (26 assertions), and the include check, which passes 50 includes in 19 files.
- **Include check:** I ran it on a copy of the code with 14 planted bad includes. It caught all 14 and flagged none of the allowed includes in the same files.
- **The game:** I ran it and captured screenshots of its window.
  - A click on End Turn ends the turn; pressing on the button and letting go elsewhere does nothing.
  - Resized to 1600 by 800 it shows side bars, and resized to 900 by 900 it shows bars top and bottom. A click on the button still works in the resized window.
  - Escape exits with code 0. In the Release build, 9 clicks took it to Turn 10.

## How to run each program
- **Terminal:** open PowerShell in the project folder and run:
  ```powershell
  $vs = "C:\Program Files\Microsoft Visual Studio\18\Community"
  & "$vs\Common7\Tools\Launch-VsDevShell.ps1" -Arch amd64 -HostArch amd64 -SkipAutomaticLocation
  cmake --preset windows-debug
  cmake --build --preset windows-debug
  ctest --preset windows-debug
  .\out\build\windows-debug\Wickdown.exe
  .\out\build\windows-debug\runner.exe
  .\out\build\windows-debug\tests.exe
  ```
  For Release, use `windows-release` instead; its programs land in `out\build\windows-release\`.
- **Visual Studio:** open the folder, pick "Windows Debug" and `Wickdown.exe`, and press F5. I didn't open Visual Studio itself, so I haven't tested this route.

## Choices I made without being told
1. **Ninja:** the presets build with Ninja, so the terminal needs the x64 developer shell. Started without `-Arch amd64`, the shell sets up x86 tools; CMake then stops with a message pointing to AGENTS.md. The shell also prints "'vswhere.exe' is not recognized", which does no harm. Both are noted in AGENTS.md.
2. **How platform starts the game:** platform declares `makeApp()`, the game defines it, and the window takes its title from the app.
3. **Resizable window:** I made the window resizable, so the letterboxing can be seen.
4. **Reading the include table:**
   - The game may include SDL directly, because the debug text needs it. Do you want that? I'd say yes until the screen part arrives.
   - "The catalog" counts as the whole vocabulary for bot and screen.
   - The programs may use all of rules.
   - Old C header names like `<stdio.h>` are refused in favor of `<cstdio>`.
5. **Event text:** the game and the runner each word events their own way. One shared formatter would mean a new shared header in rules, which needs your OK. Should I add one? I'd wait until golden replays or the expedition log need it.
6. **The turn-ended event:** its amount is 0, because the header gives a meaning only to TurnStarted's amount.
7. **Unknown enemies:** if a fight is set up with an enemy the catalog doesn't have, Debug builds stop and Release builds leave the enemy out.
8. **Extra flag and folders:** I added `/utf-8` alongside `/W4 /WX`. The programs land at the top of `out\build\<preset>\`.
9. **Not done yet:** I made no empty libraries for the parts that come later. Touch works through SDL's default of turning taps into mouse clicks, so the single "pointer" the architecture describes is left for later.
10. **Left alone:**
    - `docs\` is untouched, so ARCHITECTURE.md still says `src\main.cpp` "moves here".
    - The old `build\` folder (with its shots folders) is no longer used, but I didn't make it, so it's yours to delete.
