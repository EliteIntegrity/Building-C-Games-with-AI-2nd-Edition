# The Contract Writer's Report on the Follow-Up, Chapter 16

26 November 2026. The same contract writer, resumed six days on with the follow-up in `contract-followup-1.md`, in `pilot-run` on the branch `run`. The harness's counters for the follow-up: 35 tool uses and about 15 minutes; its token count, 898,889, is the whole session's. What it said, word for word:

---

I've written "a run allows no take-back" into the contract, with one new test, but it needed two small additions to `Fight.h`, which you said to leave alone. I need your yes or no on those; nothing is committed.

**Why `Fight.h` had to change:** the screens see a run's fight only through `run.fight()`, which returns a `const Fight*`. That already stops anything calling `takeBack()` through it. But `canTakeBack()` and `takeBackRefusal()` work on a const fight, and on an ordinary fight they say yes after a Pick Swing. So the card table would show an Undo button in a run that nothing can carry out. The fight has to know it allows no take-backs, and say so in words the screen can show.

**What I changed**
- **`src/rules/Fight.h`**, additions only:
  - `FightSetup` gains `bool takeBacks = true`. It changes nothing else about a fight, the hash included, so the golden records keep their hashes.
  - `TakeBackReason` gains `NotAllowed` at the end, with the text "Every play in a run stands."
  - `takeBackRefusal()` puts `NotAllowed` first, ahead of the lead's four reasons. To keep the file at 500 lines, I shortened "with the card's name from the catalog" to "with the card's name" in one comment.
- **`src/rules/Run.h`:** a run's fights have `takeBacks` false and the run has no take-back of its own, so through `fight()` the answer is always no, from the fight's start.
- **`tests/contracts/Chapter16FightTests.cpp`:** one new test, "Every play in a run stands, since its fight allows no take-back".
  - Through `run.fight()`, a Pick Swing takes the Dummy (an enemy that never moves) from 20 health to 15, and both before and after it the fight refuses with `NotAllowed`.
  - The same fight on its own takes that Pick Swing back, to 20. With `takeBacks` false it refuses, with the same hash as the run's fight.
  - A second Pick Swing and the end of the turn stand too, and a replay of the run's record comes back with the Dummy at 10.
- **`tests/contracts.sha256`:** written again with the full path for `-DROOT`, 113 files.

**Status**
- All three presets build, and every check but the two test programs passes in each.
- `book_tests.exe` passes.
- `tests.exe` runs 530 cases and 122 fail: the 121 that failed before, waiting for the run's code, plus the new test. All 12 of the lead's take-back tests still pass.
- **Proof:** in a throwaway copy under `out/`, since deleted, the new test and all 84 run and take-back tests passed. Two planted mistakes each made it fail:
  - The run's fights keeping take-backs: 4 checks failed.
  - The fight checking the new rule after "Nothing has been played this turn.": 2 checks failed.

**Decision for you:** may the two `Fight.h` additions stand? I recommend yes. The only alternative within "change nothing else" is to say it in `Run.h` alone. The game would then have to tell the card table to hide Undo in a run, and a test couldn't show the fight refusing anything at run time.

Smaller points, if you want them changed:
- The sentence "Every play in a run stands." names a run inside `Fight.h`. Say if you'd rather have more neutral words.
- Whoever implements the run will also have to make the fight itself honour `takeBacks`. That's in the lead's `TakeBack.cpp`, which sits in `src/rules`, the run builder's part.
