# Chapter 30's Contract Writer's Report

29 November 2026. A fresh contract writer, from `contract-brief.md`, in `pilot`, while Wickstand's builder made Wickstand ready to ship. The lead reviewed the contract and committed it as the contract's own commit. On its questions, the lead decided: `docs/DESIGN.md` stays out of the hash list, as the owner's living design; the Visual C++ runtime is built into the release, as Wickstand's is; and a bundled library whose license isn't on this computer stops the script, and any download is asked of the owner first. The harness's counters: 224 tool uses, about 56 minutes and 528,169 tokens. What it said, word for word:

---

I've written the Chapter 30 contract, uncommitted, in C:\LCPPBBG\WITH AI\pilot. It took about four and a half hours, not the two and a half you aimed for. `.\check.ps1` stops where a contract job should: in windows-debug, 15 of 16 CTest entries pass and only `tests` fails, with 13 cases (list below). All four presets build, and every check other than the two test programs passes in each, the web's included. `book_tests` passes 197 and fails 0, as before. No golden record or batch changed.

## What the contract says
`docs/SHIP.md` is the new rules document, added to the hash list. `docs/PLATFORM.md`, `docs/DESIGN.md`, `docs/WORDS.md` and `docs/WEB.md` are updated, and so are the architecture, decisions, handover, part READMEs and map.

New or changed shared headers:
- `src/game/Version.h`: `VERSION = "1.0.0"`.
- `src/screen/Pace.h`: Normal or Fast, where Fast is 50% of the table's time.
- `src/screen/run/Settings.h`: the settings and their text, `pace normal|fast` and `full_screen on|off` after the volumes. An older save reads as before.
- `src/screen/run/Expeditions.h`: an expedition, `expeditionOf()`, newest 50 first, and its text.
- `src/platform/Saves.h`, now shared: saves off the thread. It adds `saveSoon()`/`saveSoonIn()`, `saveState()` (Waiting, Kept, Failed, Replaced), `saveProblem()`, `failedSave()`, `holdSaves()` for tests, and `finishSaves()` for closing. A browser now keeps `expeditions.txt` too.
- `src/platform/Crash.h`: `crash.txt`, which the next start renames `last-crash.txt` and names on the title. The log takes out the program's folder, writes other paths as `<a path>` and the user name as `<user>`. `runner crash <log>` replays its record.
- `src/words/Words.h`: `playHelp()`, `nextMoveHelp()`, `aimWords()`.

Public interfaces for `SettingsScreen.h` and `ExpeditionsScreen.h`, plus `CardTable::setPace()`. The release (tools/release.ps1, two folders, `LICENSES.txt`, `README.txt`, and a check run from copies outside the project) is written up in `SHIP.md` with how its check works.

## Decisions I made where the brief left a choice
- **What the browser keeps for the log:** a third entry, wickdown/expeditions.txt. Windows also still writes `expedition-<seed>.txt`.
- **The version goes in logs only, never a record:** it's in the start log line, crash logs, each expedition and the folder names. Putting it in a record would have changed every golden record.
- **Full screen:** a button on the settings screen on every device, kept in `settings.txt`, and restored at start on Windows only. The title keeps its browser Full Screen button, so the older contracts hold.
- **Title layout:** I fixed only the order (New, Carry On, Practice, Journal, Expedition Log, Settings, then Full Screen) and the limits: inside the screen, at least 48 units tall, no overlaps, 320 units down or lower.
- **Splitting `src/game`:** so the two builders share no file, I moved every save, unchanged, into `RunGameSaves.cpp` and a new `DebugFightSaves.cpp`. I also added stand-in hooks `followSaves()` and `loadExpeditions()`, a `settings_` and an `expeditions_` member, `TitleInfo::crash`, and the new Asked kinds.
- **Release check triggers:** WICKDOWN_TITLE_CHECK and WICKDOWN_CRASH_CHECK, environment variables the check sets.
- **Chapter 23's test** now counts six title buttons on Windows instead of eight.

## How each test was proved
I wrote throwaway code behind every stand-in (settings, expeditions, both screens, title, pace, help words, save queue, crash text, `runner crash`) and all 14 cases passed. I then planted one mistake per case, such as "pace quick", no version drawn, a double volume step, pace ignored, finds dropped, 51 kept, no zone in the line, a help typo, no Replaced state, a failure reported as Kept, the crash log kept in a browser, the user name not removed, a wrong runner line, and version "1.0". Each of the 14 cases failed. I then put the stand-ins back.

Two flaws turned up and are fixed. One test indexed an empty log under the stand-in and crashed `tests.exe` instead of failing. One of my test helpers had the same name and parameters as a Chapter 27 helper, which broke the web's link.

## The 13 failing cases, all waiting on builders
- **Player's side (9):** Chapter 23's Windows title count, and eight Chapter 30 cases: settings text, title, settings screen, pace, expedition, newest 50, log screen, help words.
- **Shipping side (4):** newest save wins, failed save, crash log text, `runner crash`.
- The browser-keeps and version-form cases pass already, because they test only the contract's own header text.

## What I left for each builder
The owners table is at the end of `AGENTS.md`, which is now exactly 200 lines, the docs check's limit.
- **Player's side:** the `src/screen/run` files and the private parts of the new screen headers, `src/screen/table` (except the contract's `setPace()`), `src/screen/debug`, `src/words/Help.cpp`, `RunGame.h`, `RunGame.cpp`, `RunGameScreens.cpp`, `RunGameSound.cpp`, the DebugFight, DeviceApp and FightOffer files, `src/platform/Window.*`, and `tests/screen`.
- **Shipping side:** the rest of `src/platform`, `src/runner`, `main.cpp`, `RunGameSaves.cpp`, `DebugFightSaves.cpp`, `RunSave.*`, `ProblemApp.*`, tools/release.ps1, `tests/platform` and the runner check.

## For you to decide
1. `docs/DESIGN.md` isn't in the hash list, though the brief calls it part of the contract. Should it be?
2. The Windows release must start on a computer without Visual Studio. That needs the Visual C++ runtime, either linked in or its DLLs copied from Visual Studio's redist folder. Which?
3. SDL3_ttf.dll may bundle a library, such as plutosvg, whose licence isn't anywhere on this computer. `SHIP.md` tells the script to stop and name it rather than guess.

Files are in C:\LCPPBBG\WITH AI\pilot:
- docs\SHIP.md
- tests\contracts\Chapter30Tests.cpp
- tests\contracts\Chapter30ShipTests.cpp
- tests\contracts\Chapter30Helpers.cpp
