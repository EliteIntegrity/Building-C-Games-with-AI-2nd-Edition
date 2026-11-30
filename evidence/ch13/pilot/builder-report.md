# The Builder's Report, Chapter 13

19 November 2026. A fresh Claude instance (Claude Opus 5.5, as a Claude Code subagent), given the book's game as Chapter 12 left it (`fd198fc`), its standing orders, and the first build's own Chapter 13 brief, unchanged, which it read from `brief.md`, word for word. The harness's counters at its hand-back stood at 151 tool uses, 409,493 tokens and 2,518,921 ms, about 42 minutes. What it said, word for word:

---

I've done everything the brief asks, and nothing is committed. `.\check.ps1` passes on the project: it took 33 seconds with the build folders already made, and about 100 seconds from scratch on a copy. No contract, shared header or file in `src/` changed.

**The four checks.** Each is a CMake script that CTest runs, so CTest now runs 8 tests instead of 4:
- **Length check** (`tests\CheckLengths.cmake`): fails on a line of code over 80 characters or a file of code over 500 lines. "Code" means the C++, CMake and PowerShell files in `src\`, `tests\` and the top folder.
- **Test file check** (`tests\CheckTestFiles.cmake`): fails on any C++ file in `tests\` that isn't listed in `tests\CMakeLists.txt` for its program. It reads each program's file list from the build itself, so it doesn't rely on parsing the CMake file.
- **Whole numbers check** (`tests\CheckWholeNumbers.cmake`): fails on `float` or `double` in `src\rules`, and on decimal numbers like `0.5` or `1e3`, which are doubles without the word. It ignores comments and strings, so "double quotes" in a comment is fine.
- **Contract check** (`tests\CheckContracts.cmake`): compares every file in `tests\contracts` with `tests\contracts.sha256`, a list of each file's hash. I made the list from your last commit and confirmed every hash matches git's committed copy. A changed, added or missing contract fails, so a contract change can't pass without a visible change to that list. When you commit a contract, you remake the list with `cmake -DROOT=. -DWRITE=ON -P tests/CheckContracts.cmake`.

**New golden records** in `tests\records`, each saved the way the game saves a fight, with the starting deck and no find:
- `bats-1.txt`: a win against two Drip Bats. The first bat's death gives the other Might.
- `worm-1.txt`: a win against the Tunnel Worm. Its chance picks Lash, then Crush, and its below-half rule takes effect.
- `mother-10.txt`: a loss to the Swarm Mother. Her chance picks Sting and Shelter, and she calls four times, including once when five enemies are already alive so no bats arrive.

The runner check now replays every record to its hash. It also fails on a record without a hash, or a hash without a record. All four records replay to the same hashes in Debug, Release and the AddressSanitizer build.

**AddressSanitizer preset.** `windows-asan` is the Debug build with AddressSanitizer turned on. Each preset also has a workflow that configures, builds and tests it.

**The one command.** `check.ps1` runs the debug, release and asan workflows in turn and stops at the first failure with exit code 1. AGENTS.md now names it, in the Rules list and under "Building and Running", as the command to run before saying a job is done. It also documents the checks, the contracts list and the records.

**How I tested the checks:**
- Each check caught every problem I planted in broken copies of the files, and passed the tricky cases that should pass.
- On a full copy of the project, `check.ps1` stopped at a compile error without running any tests, and stopped at an 81-character line.
- I planted a test that reads memory after it's been moved. Debug and Release both passed it; only `windows-asan` caught it.

**Decisions for you:**
- **Book tests.** You wrote "built into `tests.exe`", but AGENTS.md puts the book's tests in `book_tests.exe`. So the check requires `tests\book` files to be in `book_tests.exe` and everything else in `tests.exe`. Moving them all into `tests.exe` would be a much bigger change.
- **Which files count.** The 500-line limit covers code only, not docs, data or records, and a file of exactly 500 lines passes ("not over 500", as the brief says; AGENTS.md says "under 500"). Say if you want it wider.
- **Where it stops.** It stops at the first failed step: a configure, a build, or one preset's test run. Within a test run, all of that preset's tests still run, so you see every failure at once. One setting in `CMakePresets.json` would make it stop at the very first failing test instead.
- **Your list.** I wrote "only I change that list" into the contracts rule in AGENTS.md, in your voice.
- **Swarm Mother record is a loss.** My simple player never beat her with the starting deck in 20 tries.

**Things to know:**
- The `windows-asan` programs only start where Visual Studio's build tools are on the PATH. `check.ps1` and CTest always run inside them.
- I didn't touch `docs/`. The "How It's Tested" section in `ARCHITECTURE.md` doesn't mention the new checks yet.
- The shared headers could be protected with a hash list the same way as the contracts, if you'd like.
- I once listed the folder names in my scratchpad folder, outside the pilot folder, by mistake. I read no files there; everything else stayed in the pilot folder.
- The tools I used are kept in `out\ch13\` (git ignores it). `make_records.cpp` played and saved the records, and `probe` holds the scripts that made the broken copies.

**To check it:**
1. Run `.\check.ps1`. It should end with `check.ps1 passed`.
2. Read `git diff` and the new files.
3. In Git Bash, `sha256sum -c tests/contracts.sha256` confirms the list independently.

Changed files are all in `C:\LCPPBBG\WITH AI\pilot`:
- AGENTS.md
- CMakeLists.txt
- CMakePresets.json
- tests\CMakeLists.txt
- tests\CheckRunner.cmake

New files, in the same folder:
- check.ps1
- tests\CheckLengths.cmake
- tests\CheckTestFiles.cmake
- tests\CheckWholeNumbers.cmake
- tests\CheckContracts.cmake
- tests\contracts.sha256
- tests\records\bats-1.txt and bats-1.hash
- tests\records\worm-1.txt and worm-1.hash
- tests\records\mother-10.txt and mother-10.hash
