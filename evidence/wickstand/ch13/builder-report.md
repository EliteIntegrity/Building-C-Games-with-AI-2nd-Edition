# Wickstand's Checks and One Command, Chapter 13

20 November 2026. A fresh Claude instance (Claude Opus 5.5, as a Claude Code subagent), given Wickstand's folder with the bats committed as `6314de7`, its standing orders, and the brief in `brief.md`, which it read from that file, word for word. Midway, a message added one job: Chapter 5's writer had found that the border check passed on no files when run by hand with a relative path. The harness's counters at its hand-back stood at 123 tool uses, 476,211 tokens and 3,014,934 ms, about 50 minutes. What it said, word for word:

---

Everything the brief and your mid-job message asked for is done, and `.\check.cmd` passes: all three builds, 14 checks on each, about 13 seconds. Nothing is committed.

**The three checks, now run by CTest**
- **Sizes** (`tests\sizes.cmake`): fails on a code line over 80 characters or a file over 500 lines. It counts characters, not bytes, so a line with "−" or "²" isn't wrongly flagged.
- **Test files** (`tests\test_files.cmake`): asks the test program for its list of test cases and fails on any file under `tests` whose test cases aren't in it. That catches a file in a subfolder, or one ending `.cc`, that the build would miss.
- **Contract** (`tests\contract.cmake` with the list `tests\contract.txt`): the list has a hash of each of the contract's 25 files. All 25 hashes match your last commit exactly. If someone changes a contract file, the check fails and prints the new line for the list, so the change shows in the diff as a change to the list.
- Each check is also run on deliberately broken sample files, to show it finds every fault, and on an empty folder, to show it fails rather than passes.

**Your extra item (the borders check):** it now works with a relative path (either slash, from any folder) and fails when it finds no files, whether the folder is missing or empty. Two new tests show both: `borders-from-a-relative-path` and `borders-fails-on-nothing`.

**AddressSanitizer:** a new `windows-asan` preset builds the tests with AddressSanitizer and runs them (`cmake --workflow --preset windows-asan`). All tests pass under it. As a check that it really catches bugs, a small throwaway program with a deliberate overflow, built the same way, was stopped at the right line.

**The one command, `.\check.cmd`:** it sets up Visual Studio's tools itself and runs every build in turn. It's a batch file because a default PowerShell window won't run `.ps1` scripts, and I added a `.gitattributes` rule so it keeps Windows line endings. I tested it on a file that won't compile, a line that's too long, a missing Visual Studio and a build with no workflow; each stops at the right step and exits with 1. The first version printed the failure but still reported success; I found the cause and fixed it. `AGENTS.md` now says to run it before calling a job done.

**Files I split to get under 500 lines**
- `src\look\look.cpp` (1,135 lines) became six files. The shared colours and drawing helpers moved to a new private header, `paint.h`.
- `tests\flow_tests.cpp` (530 lines) became `flow_tests.cpp`, `flow_card_tests.cpp` and a shared `flow_scripts.h`.
- Every moved line is unchanged, apart from two default arguments and 13 helpers marked `inline`. There are still 238 test cases and 799,407 assertions.
- The game itself ran for 5 seconds with no window and no sound, then closed cleanly.

**Decision for you:** two contract test files are also over 500 lines: `rules_bat_tests.cpp` (1,576) and `rules_chamber_tests.cpp` (862). Splitting them would change the contract, which the third check exists to prevent. So the size check allows just those two, by name, and says so every time it passes. Shall I split them, moving each test unchanged and updating their lines in the contract list? I'd say yes.

I also updated `AGENTS.md`, `ARCHITECTURE.md` and `DECISIONS.md` (new decision 15, plus the open question above).

**To check:** run `.\check.cmd` in the game's folder, and use `git diff --color-moved` to see that the splits are pure moves.
