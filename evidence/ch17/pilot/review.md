# The Review, Chapter 17

26 November 2026. The lead's review of the work in `builder-report.md`, before it was committed on the branch `table`.

- **The quick look:** only the table builder's rows changed: the new `src/screen/table`, the debug fight screen passing everything to it, and the table's tests. The public part of `FightScreen.h` is unchanged.
- **The checks:** `.\check.ps1` in `pilot-table` ended "check.ps1 passed: every preset built, and every check passed in each: windows-debug, windows-release, windows-asan."
- **By its pictures,** kept in `pictures` beside this file: the Swarm Mother's crowd sits in two rows, as John asked; Undo is greyed with "Trim the Wick drew a card."; an intention shows its parts; and the Dim and the Dark hide what they should. Missing pictures draw as labeled boxes until the art goes in with Chapter 21.
- **Its questions, decided:** Undo reaches the game through one new kind of ask in `FightScreen.h` and three lines in `src/game/DebugFight.cpp`, both outside its rows, so the lead applies its `takeback.patch` at the merge. In a run, the fight itself now refuses take-backs, by the run's contract, so Undo greys there with "Every play in a run stands." The palette moves to `src/screen` at the merge, for the run's screens to share. Escape with a pile open, and the debug drawing it made unused, are for the merge too.
- **Feel** is for John to judge when he plays, with every timing in `Timings.h` to tune.

Committed on `table` as `e94f0de`.
