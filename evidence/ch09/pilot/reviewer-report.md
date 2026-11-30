# The Reviewer, Chapter 9

19 November 2026. Codex was out of tokens until 21 November, so, at John's word, a fresh Claude instance (Claude Opus 5.5, as a Claude Code subagent) reviewed the book's Chapter 8 commit, `3bc97c5`, as the book's fallback for readers without Codex. It was given the game's folder, its standing orders, and the brief in `review-brief.md`, word for word, with leave to build and test but to write nothing except its report. The harness's counters at its hand-back stood at 75 tool uses, 367,517 tokens and 1,345,854 ms, about 22 minutes. Its report is in the game as `docs/reviews/3bc97c5.md`, committed as `1cda752`, "Add the review of 3bc97c5". What it said when it handed back, word for word:

---

I've written the review to `C:\LCPPBBG\WITH AI\pilot\docs\reviews\3bc97c5.md` and changed nothing else. Nothing in the commit is a must fix: there's one should fix and four could fixes.

I built and tested the branch's latest commit, `66327bc`. Its `src/` is the same as `3bc97c5`'s, since the later commit only adds the book's Chapter 8 tests. Debug and Release build cleanly with every warning an error, and all three test runs pass. The runner's replay of the golden record gives the saved hash, and the game starts and keeps running with the offscreen video driver and silent audio.

**Findings, in the brief's order:**
1. **Bug, could fix** (`src/game/ProblemList.cpp:70-88`): the problem list's mouse wheel scrolls 3 lines for every wheel event, however small, so a touchpad races through the list. Its flip on `SDL_MOUSEWHEEL_FLIPPED` also undoes the system's natural scrolling, the opposite of what its comment says. The fix is to scroll by `event.wheel.integer_y` and drop the flip.
2. **Bug, could fix** (`src/game/EventText.cpp:31-44`): with two Drip Bats, the list of what happened says "the Drip Bat" for both, so you can't tell which one a play hit. The boxes are both labeled "Drip Bat" too.
3. **Missing check, should fix:** the commit adds `Foe`, `foeName()`, `foeNamed()`, `foeEnemies()` and a new `starterFight()` to the rules, and no test calls any of them. Nothing checks that the fight the game and runner make is the one the golden record was made from, though `AGENTS.md` has the golden hash saved with the runner. The report lists the engine tests to add, in a new file outside `tests/contracts/`.
4. **Missing check, could fix** (`src/runner/main.cpp`): without a foe named, the runner replays a bats record as a Pale Crawler fight. A bats fight that never aimed at the right-hand bat (say, nine `end` lines) replays cleanly and prints a hash for a fight that never happened. The fix is to take the foe from the `<foe>-<seed>.txt` file name, and to warn when the replay leaves the fight unfinished.
5. **Trouble later, could fix:** `content` has two helpers named `quoted()` that do different jobs (`Fields.cpp:12`, `Fingerprint.cpp:15`). Only the fingerprint's one escapes quotes, so the next instance could easily use the wrong one.

The report also lists six things that look odd but are right, so the fixer leaves them alone. Among them: the loader's own JSON builder, and the checks that look at unsigned numbers first.

It ends with three notes for you, not the fixer:
- `content` is already 1,818 lines, against the architecture's rough size of 1,000 for the whole part, with finds, discoveries and Gear still to come.
- The foe choice is the first thing the game does that its record doesn't hold, until Chapter 16's record says how a run began.
- The runner can't yet load another data folder, which the architecture promises for the balance batches.
