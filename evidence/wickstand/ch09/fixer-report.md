# The Fixer's Report, Wickstand's Chapter 9

20 November 2026. A fresh Claude builder, from `brief.md`, fixed what the review in `review-part2.md` marked should fix, with John's two playtest points and the lead's two decisions. The harness's counters: 139 tool uses, about 23 minutes and 342,535 tokens. What it said, word for word:

---

Wickstand's Part 2 review is dealt with: all three should-fix items are fixed, both of John's playtest points are in, and 1.3 is done the way he decided. At the end, `.\check.cmd` said "check: all 3 presets built, and every check passed with each" and exited with 0, with 17 of 17 checks passing in each preset. Nothing is staged or committed, and no golden fingerprint changed, since nothing changes play.

## What I fixed

**1.1, two saves at one step got one name.** A saved record is now named by its seed, steps and calls, such as `seed-41-step-360-call-3.txt`.
- The change is in `src/flow/dev.cpp`, with the comments in `flow.h` and `files.h` updated.
- I updated the existing name check in `tests/flow_dev_tests.cpp` and added a test with two cases: a dev command between two saves, and a card chosen between them. Each pair of saves gets different names at the same step.
- Decision 19 replaces 17, and 17 is marked "Replaced by 19." The examples in `AGENTS.md` and `ARCHITECTURE.md` are updated.

**1.2, `check.cmd` passed a crashed preset.** It now uses `cmake --workflow ... || (...)`, so any exit code but 0 fails.
- A probe confirmed that `if errorlevel 1` misses -1073741819 and that `||` catches it.
- I built a stand-in `cmake.exe` in the scratchpad that ends every workflow the way a crash does. The committed script said "all 2 presets built, and every check passed" and exited with 0. The fixed one stopped at the first preset and exited with 1.
- As `AGENTS.md` asks after any change to the script, I also made it fail with real builds: a file that doesn't compile and a 112-character line each gave exit 1. I deleted both files afterwards.

**4.1, the contract check missed unlisted files.** `tests/contract.cmake` now finds every file of the contract's kinds and fails on any the list doesn't hold, printing the line to add. The kinds are the five fronts plus `systems.h`, `tests/rules_*.cpp`, `tests/rules_*.h` and `tests/records/*.txt`.
- I planted one unlisted file of each kind in `tests/contract`, which are all found. I also planted a fingerprint, which correctly isn't reported, and a new rules test listed by its path alone, which is reported only as having no hash yet.
- Against a copy of the real list with one line removed, the check named `tests/rules_dev_tests.cpp` and printed its line.

**1.3, at 0 health, a win comes first.** The `setHealth` comment in `run.h` now says the run is won when the next step reaches the end. A new test in `tests/rules_dev_tests.cpp` covers it.
- The contract check flagged exactly those two files, and I updated their two lines in `contract.txt`.
- `systems.h` already said the win is checked first, so it needed nothing.

**2.1:** nothing changed.

**Playtest, Heavy Pick:** the card now says "Your swings deal 3.6 more damage. A swing starts at 12." It wraps to four lines in the card, which fits. The comment above the card sentences now says "a sentence or two".

**Playtest, card numbers:** the new `tests/look_words_tests.cpp` checks every number on each card against `tuning.h`, and tests its own number reader too. To prove it, I set Heavy Pick to 3.5 and Light Boots to 12% for one build. It failed on both cards, saying "the card says 3.5, 12, but the tuning makes 3.6, 12" and "the card says 12%, but the tuning makes 10%". I then put the sentences back.

I added notes to `AGENTS.md` on the new contract kinds, the card test, the `||` lesson, and the fact that a comma splits a doctest filter in two.

## Could fix, left for you

- **1.4:** after a skip from before 0:45, the first ring's banner is lost.
- **1.5:** keys pressed after Save in the same frame end up in the saved record.
- **1.6:** the replay check counts no steps on a step line with spaces before it.
- **1.7:** the check of sizes reads `.claude` and `.vscode` folders, and the one command runs personal presets.
- **3.1:** the replay tool has its own copy of `replay`'s switch, and warning C4062 (`/w44062`) is off.
- **4.2:** the replay check's every-second faults are never shown to fire.
- **4.3:** the program's test opens the dev screen while the lamp is still lighting, so its commands make no call.
- **4.4:** the rest of its missing tests. Its 1.3 test is now done.
- **5.1:** the five CMake checks each carry a copy of the same harness.
- **5.2:** four contract files are near 500 lines. `rules_dev_tests.cpp` is now 408 lines too.
- **5.3:** there are three `clockText` functions and three writers of a fingerprint's hex.
- **5.4:** `record.cpp`'s example still says version 0.3.0.
- **From before these commits:** the extra fast-math flags `CMakeLists.txt` doesn't refuse yet.

## In the review, and side effects to flag

- **1.1's reasoning:** "the pair never repeats" is slightly off. Two saves with no call between them share a name, but they hold the same record, so nothing is lost. Decision 19 says so.
- **Dev screen overflow:** the longer names run about two characters past the dev screen's panel with the game's own 19-digit seeds. The look isn't in the report, so I left it. The fix would go in `src/look/dev.cpp`.
- **Design and decisions:** Heavy Pick's card is now two sentences, where `DESIGN.md` says one, and I left the design alone. Decision 9 says the balance runs change only `tuning.h`, but now changing an upgrade's number means changing its card too. I said so in `ARCHITECTURE.md` (step 4) and `AGENTS.md`, but didn't add a decision. Both are your call.
- **A note in `AGENTS.md`:** it says the check of sizes leaves out the planted folders, but it leaves out only `tests/sizes`. I left that alone.
- **Everything else I checked holds,** including the 5.2 line counts and the claims in 1.4, 1.6, 3.1, 4.2 and 5.4.

To check my work, run `.\check.cmd`. To rerun the 1.2 probe, put the stand-in's folder first on PATH and set `VSCMD_ARG_TGT_ARCH=x64`. The stand-in is `<scratchpad>\fakebin\cmake.exe`, and the committed script is beside it as `old_check.cmd`.

New files (untracked):
- `C:\LCPPBBG\WITH AI\wickstand\tests\look_words_tests.cpp`
- the planted files under `C:\LCPPBBG\WITH AI\wickstand\tests\contract\src` and `C:\LCPPBBG\WITH AI\wickstand\tests\contract\tests`
