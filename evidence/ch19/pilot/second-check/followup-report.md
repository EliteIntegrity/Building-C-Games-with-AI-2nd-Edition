# The Run Builder's Report on the Second Check's Follow-Up, Chapter 19

26 November 2026. The run's builder, resumed with the three rules in `decisions.md`, in `pilot-run` on the branch `run`. The harness's counters for the follow-up: 42 tool uses and about 24 minutes; its token count, 567,263, is the whole session's. What it said, word for word:

---

# Follow-up: the first build's three rules, adopted

All three rules are in, and the first build's tests for them now pass. `.\check.ps1` still fails, but only on the four Chapter 21 picture tests, as you expected. Every other rule is as it was, and nothing is committed.

## What `.\check.ps1` said
It stopped in `windows-debug`: "check.ps1 FAILED: the windows-debug preset failed". Of CTest's 11 tests, the one that failed was `tests`, and all of its failures are in `tests/contracts/Chapter21ListTests.cpp` (4 test cases). `book_tests`, `canvas_tests` and all 9 machine checks passed there, `pictures` among them.

Because `check.ps1` stops at the first failure, I then ran the standing orders' check for each preset. All three presets build, and in each:
- The 9 checks other than the two test programs pass.
- `tests.exe`: 624 of 628 test cases pass, and the only failures are those four Chapter 21 cases.
- `book_tests.exe` passes: 186 test cases, 4 skipped. It now has 11 expected failed assertions, down from 14.

## The three rules

**1. A camp refuses a trim at 10.**
- `RunAllows.cpp` refuses Trim when the lamp is at `MAX_LIGHT`. Rest stays allowed at full health, and a discovery's `trim_lamp` outcome still works at 10.
- The camp screen dims the button at 10 and says "The lamp burns as bright as it can".

**2. A cache gives 50 silver once the hero has every find.**
- In `RunSteps.cpp`, the cache gives the silver whenever its GainFind finds nothing left to give.
- The cache screen now shows "It holds nothing you don't carry already" and then the silver, in the silver color.
- **Decision for you:** the 50 is a fixed number, `CACHE_SILVER`, in the internal `RunSteps.h`. As a placeholder it belongs in `RunTuning`, but that would change `Tuning.h`, `docs/DATA.md`'s table and the loader, which goes beyond the OK you gave. I can move it there if you like.

**3. Arriving at a place wakes the finds' `place_entered` triggers.**
- They wake after Moved and before anything at the place happens, so a fight there starts at the healed health.
- Each find that isn't broken acts in order. FindWoke comes just before its first effect whose condition holds, and conditions are judged at the lamp's level.
- Outside a fight, only a Heal aimed at the hero has anything to land on, and it heals as the Heal outcome does. Other effects do nothing.
- I added `tests/engine/RunPlaceTests.cpp` (2 test cases) for this, rather than adding to the contract.
- **Decision for you:** the data still can't name `place_entered`, because the loader refuses the word. Accepting it would change `docs/DATA.md`'s list of moments and the problem wording that the Chapter 11 contract tests check. Want me to open it?

## Contract files changed, with your OK
- **Comments:** `src/rules/Run.h` (the Cache bullet, the PlaceEntered paragraph and the camp's Trim), `src/rules/Trigger.h` (PlaceEntered) and `docs/DATA.md` (the `place_entered` paragraph).
- **Tests:** `tests/contracts/Chapter16CampTests.cpp`.
  - A trim at 10 is now checked as refused.
  - The cache test, renamed "A cache is a find the hero hasn't got, or silver if there's none", now expects `SilverChanged 50`.
- **Hash list:** `tests/contracts.sha256` was rewritten. Only those four files' lines changed.

## Everything else changed
- **The first build's tests:** in `tests/book/Chapter16PlaceTests.cpp`, the three tests' `expected_failures` are off and their comments are updated.
- **`AGENTS.md`:** the book's Chapter 16 tests are now counted as 39 passing, with 3 expected failures instead of 6, plus a paragraph naming the three rules taken.
- **My other files:**
  - `src/content/Words.h`: a comment only.
  - `src/rules/RunSteps.h` and `.cpp`, and `RunAllows.cpp`: the rules above.
  - `src/screen/run/RewardCamp.cpp` and `EndScreens.h`/`.cpp`: the camp and cache screens.
  - `tests/screen/run/RunScreenTests.cpp`: the cache screen's test now checks the silver.
  - `tests/CMakeLists.txt`: lists the new engine test file.

## One thing you should know
The scratchpad is shared with other sessions, and my old build script there had been rewritten to build `C:\LCPPBBG\WITH AI\pilot-content`. I ran it once before noticing, so it ran a build in that worktree. It had nothing to compile and only re-copied the DLLs, and no source there was touched. Since then I've used a script of my own, `run-builder-build.ps1`, which builds only `pilot-run`.
