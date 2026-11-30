Read `AGENTS.md` first, as always, and then `docs/HANDOFF.md`. This job is the first of several that bring the card table's look up to the first build's, as the look survey planned. Read the survey, `C:\LCPPBBG\WITH AI\evidence\ch29\pilot\look-survey\README.md`, above all "The Plan" and its "Job 0, the seams". Its pictures are beside it.

Your job is Job 0, and it changes nothing anyone can see. It moves code so that the jobs after it, which run at once, each own files of their own and never touch the same one:

- the lamp's part of the top bar, out of `TableHero.cpp` into `TableLamp.cpp` and `TableLamp.h`;
- the next move, out of `TableEnemies.cpp` into `TableBubble.cpp` and `TableBubble.h`, called with the box it goes in;
- the piles and buttons, out of `TableHero.cpp` into `TablePiles.cpp`;
- an empty `TableAmbience.cpp` and `TableAmbience.h`, already called from `CardTable.cpp`'s update and draw, at the place the cave's life will draw;
- the next move's tests, out of `EnemyPanelTests.cpp` into `NextMoveTests.cpp`;
- each new file's first comment, `src/screen/table/README.md`, and the map made again.

Where the survey's split doesn't fit the code as it is, choose the nearest that keeps the jobs' files apart, and say what you chose. The jobs after you are the layout (`TableLayout`, `TableFigures`, `TableHero`, `TableEnemies`), the bubble (`TableBubble`, `Icons`), the lamp and the Dark (`TableLamp`, `Lamplight`, `TableEffects`), the cave's life (`TableAmbience`, `BlowShapes`), and the rest of the table (`TablePiles`, `Cards`, `CardTable`'s end banner, a new `TableHelp`).

**Nothing on screen may change, and nothing in a run.** Every test passes unchanged, but for the next move's tests moved to their own file, and no golden record or batch changes. Show it with the survey's own tools, in `look-survey\tools`: draw the book's game's pictures from the survey's plans at `c694a9f` and again after your change, and compare them pixel for pixel. Say how many differ, which should be none.

You work in `C:\LCPPBBG\WITH AI\pilot`, on `pilot`. Another builder is writing a contract for the canvas in a worktree of its own, `C:\LCPPBBG\WITH AI\pilot-canvas`: don't touch that folder, and change nothing in `src/screen/draw` or `tests/contracts`. Use no more than 8 processors, play no sound and show no window (SDL_AUDIO_DRIVER=dummy, SDL_VIDEO_DRIVER=offscreen); the browser check runs Edge headless and muted, which is fine. Download nothing, write nothing to the Desktop, and change nothing in `C:\_tools`. Run `.\check.ps1` at the end. Don't commit. Report what moved where, what you chose where the plan didn't fit, the pictures' comparison, and what the check said.
