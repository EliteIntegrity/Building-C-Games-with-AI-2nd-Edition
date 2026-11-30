# The Builder's Report, Chapter 9

A fresh Claude instance (Claude Opus 5.5, as a Claude Code subagent), given only the game's folder on `main`, the standing orders, the documents they point to, and the brief, on 11 November 2026. Codex's report (`codex-report.md`) was already committed in `docs/reviews/40e3d06.md`. When it finished, its counters stood at 32 minutes, 106 tool uses and about 386,000 tokens. Its report, word for word:

---

I've fixed all five findings in the report: the two marked **must fix** and the three marked **should fix**. None were marked **could fix**, so there's nothing to list for you there. I reproduced each one with a failing test before changing any code, and every test passes now. Nothing is committed.

**What I fixed**
- **1.1, numbers too big to read:** the loader now turns the parser's overflow into a problem, such as `cards.json: Has the number 1e1000, which is too big to read`, and still checks the other files. The parser doesn't say where the number is, only what it is, so the problem quotes the number instead of a line. A line and column would need a second pass through nlohmann's parser; I can add that if you want it.
- **1.2, overflow in a fight:** amounts are now added in 64 bits and capped at the most an int holds. The old code wasn't just undefined in theory: a card that should raise the Light to 10 put the lamp out, and two big Guard gains left Guard at -2.
- **1.3, runner started from the PATH:** given only its name, the runner now looks for itself where cmd.exe would: the current folder, then the PATH. Before, from a folder holding other data, it quietly replayed with that data, printed the wrong hash, and still exited 0.
- **1.4, short fights:** the runner stops ending turns once the fight is over, prints every event and returns 0.
- **3.1, fingerprints:** the game now saves `saves\<fight>-<seed>.fingerprint` beside each record, written like the `.hash` file. The runner refuses a record saved with other data and says why. The record's format and `Record.h` are unchanged.

**How I checked it**
- Both presets build with no warnings, and CTest passes all 5 tests in each. Those are `tests.exe` (93 test cases, 20,714 assertions), the include check, and 3 new runner checks.
- The runner checks are in a new `tests\RunnerChecks.cmake` and start the real runner. They have to, because the tests aren't allowed to use the runner's code.
- The golden record still replays to 13209838092158178478, and the game starts in both builds.

**Choices I made without being told**
- **Stamina and Guard now stop at 2,147,483,647**, and Light still runs from 0 to 10. The data files accept the same values as before. The Guard event reports what was really gained, so it says 0 once Guard is capped. Normal play is unchanged; the golden hash proves it.
- **Records without a fingerprint still replay.** That covers the golden record and older saves. The runner adds a note giving the data's fingerprint, because refusing them would break the golden replay in `AGENTS.md`.
- **The PATH search is the best the standard library can do.** Microsoft's `_get_pgmptr` would be exact, but the runner isn't allowed to use it.
  - One small function turns off Visual C++'s C4996 warning about `std::getenv`, which `/WX` makes an error.
  - The search skips the current folder when `NoDefaultCurrentDirectoryInExePath` is set, as cmd does. This session sets it, and without that check the runner picked up the wrong copy.
- I updated `AGENTS.md` to cover the saves, the runner and the new checks.

**Worth knowing**
- No test covers the game writing the `.fingerprint` file, because that only happens when a fight is played to the end with the mouse.
  - To check it by hand, finish a fight and replay its save, which should work.
  - Then change `startingHealth`, build, and replay it again. The runner should refuse it.
- `src\runner\main.cpp` is now 484 lines, so the next change to the runner will mean splitting it.
- Outside the report, so I left it alone: a damage effect's `times` can be as large as an int holds, so one card could take billions of hits to resolve.

**Is anything in the report wrong?**
I found nothing wrong. One nuance on 1.3: only launchers that pass the bare name, like cmd, hit the bug. PowerShell passes the full path, so the commands in `AGENTS.md` always worked.

Files changed, all in `C:\LCPPBBG\WITH AI\game`:
- `src\content\Load.cpp`
- `src\rules\Effects.cpp`
- `src\rules\Resolver.h`
- `src\runner\main.cpp`
- `src\runner\CMakeLists.txt` (comment only)
- `src\game\DebugFight.h`
- `src\game\DebugFight.cpp`
- `src\game\main.cpp`
- `tests\content\LoadTests.cpp`
- `tests\CMakeLists.txt`
- `tests\RunnerChecks.cmake` (new)
- `AGENTS.md`
