# The Fixer's Report, Chapter 9

19 November 2026. A fresh Claude instance (Claude Opus 5.5, as a Claude Code subagent), given the game's folder with the review committed as `1cda752`, its standing orders, and the brief in `brief.md`, word for word. It's the first build's brief, with "Codex" made "a second instance" and the commit named. The harness's counters at its hand-back stood at 69 tool uses, 219,628 tokens and 636,743 ms, about 11 minutes. What it said, word for word:

---

I fixed the report's one **should fix** (finding 3) and left its four **could fixes** alone. I found nothing in the report that's wrong. Nothing is committed.

## What I fixed: finding 3, the game's fights have no tests

I added two test files and listed them in the `tests` target:

- **`C:\LCPPBBG\WITH AI\pilot\tests\engine\StarterFightTests.cpp`**, with five test cases:
  - the foes' names, and that each name finds its foe again;
  - each foe's enemies;
  - the setup `starterFight()` makes;
  - that every foe's fight passes `checkSetup()` with the real data;
  - that the game's fight against the Crawler from seed 7 replays the golden record to the hash in `first_fight.hash`.
- **`C:\LCPPBBG\WITH AI\pilot\tests\engine\ProblemTextTests.cpp`**, with one test case: `problemText()` for a problem with an entry and for one without.
- **`C:\LCPPBBG\WITH AI\pilot\tests\CMakeLists.txt`** lists both files. A two-line comment says the tests in `contracts/` are yours and our own tests go in `engine/`.

`tests.exe` now has 123 test cases and 4,115 assertions, up from 117 and 4,073. Nothing in `src/`, `tests/contracts/`, `docs/` or `AGENTS.md` changed.

I followed the report's list of checks, with three small changes:
- **The names are pinned.** The test also checks the words "crawler" and "bats". The record files and the runner commands in `AGENTS.md` use them, and the report's round-trip check alone would still pass after a rename.
- **The golden replay uses the tuning.** It makes the fight from the data's tuning, as the game and the runner do; the report wrote the health in as 50. It's the same fight today. But if the tuning's health changed, the report's version would still pass while the runner printed a hash that no longer matched. The test also compares the setup field by field with the contracts' `firstFight()`.
- **`problemText()` has its own file**, because it belongs to `content`, not to the starter fight.

To prove the new tests can fail, I broke `starterFight()` for one build. I dropped the most health, set the Light to 5 and gave the bats fight one bat. All 117 contract cases and all the book's tests still passed, which is the report's point. The new tests failed 7 checks, the golden hash among them. Then I restored the file, and `git diff -- src` is empty.

## What I didn't fix: the could fixes

1. The problem list's mouse wheel scrolls 3 lines for every event, so a touchpad races through the list. Its flip also undoes macOS's natural scrolling.
2. With two Drip Bats, the event list and the enemy boxes can't say which bat is meant.
4. With no foe named, the runner replays a record against the Pale Crawler. A bats record that never aimed at the right-hand bat replays as a Crawler fight, prints a hash and exits with 0.
5. `content` has two helpers named `quoted()` that do different jobs.

## Is the report right?

I checked every finding against the code, and each one holds:
- **Finding 1** matches the SDL 3.4.4 header in `third_party`: line 501 says what FLIPPED means, and `integer_y` exists.
- **Finding 2:** the commit did change `DebugDraw.cpp`, but not the lines the report cites, which date from a5543a2. So "neither changed in this commit" is right.
- **Finding 4:** I reproduced it with a scratch record in the git-ignored `out\` folder, then deleted it. Nine `end` lines from seed 7 lose the bats fight, which refuses a tenth. Replayed with no foe named, the same record prints a Crawler-fight hash, `37b704190e530cfa`, and exits with 0.
- **Finding 5** is about names that read alike. Both helpers are in anonymous namespaces, so the build doesn't mix them up.
- **The numbers** it quotes all match what I got: the test counts, the hash `a3e1d7c3cb4d6575`, and `content`'s 1,818 lines.

## How to check it

In the developer PowerShell from `AGENTS.md`:

```powershell
cmake --build --preset windows-debug
ctest --preset windows-debug
.\out\build\windows-debug\tests.exe --source-file=*engine*
```

The last line runs only the new tests: 6 test cases and 42 assertions. CTest passes all three of its tests (`tests`, `book_tests` and the include check) in both Debug and Release. I didn't start the game, because nothing in it changed.

---

## The First Follow-Up

The follow-up in `followup-1.md` asked for findings 4 and 2 as well, and to leave 1 and 5. The harness's counters for it: 61 more tool uses and about 16 minutes, with the session at 342,336 tokens in all. Its answer, in short, kept whole in the session's transcript:
- **Finding 4:** with no foe given, the runner takes the foe from the record's file name, through two new rules functions, `recordFileName()` and `foeOfRecordFile()`. A replay whose choices run out before the fight is over says so, prints no hash and exits with 1. A new CTest test, `tests/CheckRunner.cmake`, runs the runner itself, and the instance broke the runner twice to see it fail.
- **Finding 2:** two enemies with one id are the "Left" and "Right" Drip Bat, in the boxes and in the list of what happened, through a new `rules::enemyName()` with five tests.
- **Its three questions:** keep `enemyName()` in a rules-only header and decide at Chapter 14 whether the screen may use it; add a warning when a named foe contradicts the file's name; and add a sentence to `docs/ARCHITECTURE.md` about the runner's check.
- **The numbers:** 129 test cases and 4,142 assertions, CTest's four tests passing, and the golden hash unchanged.
