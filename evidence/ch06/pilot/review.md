# The Review of the Builder's Work, Chapter 6 (Pilot)

18 November 2026. The lead's review of the builder's work in `builder-report.md`, against the contract its own AI had written, `35a2f42`.

## The Quick Look

- **No contract file changed.** `git diff` names none of `Card.h`, `Effect.h`, `Catalog.h`, `Choice.h`, `Event.h`, `Fight.h` or anything in `tests/contracts`.
- **Twelve files:** nine changed and three new, in the rules (`Card.cpp`, `Catalog.cpp`, `Fight.cpp` and the build list), the game (the debug screen, a new `EventText` for one sentence a kind of event, the deck in `main.cpp` and the build list), the runner and the standing orders. 777 lines added and 91 removed, which `runs\review-diffstat.txt` lists.
- **Outside the job, explained:** the runner, which would have printed "Unknown" for most events, and a note in `AGENTS.md` on starting the game unseen and silent. Both are in the report.
- **Every file is under 500 lines,** though `DebugFight.cpp` is at 461, and the report says Chapter 7 will need to split it.

## The Checks

From a clean build, by `runs\checks.ps1`: the Debug build has no warnings, CTest passes both its checks, and the test program runs 23 test cases with 438 assertions, all passing. That's Chapter 5's 5 and the contract's 18, which the contract writer's own throwaway code also passed, so the builder's code and the proof agree on every one.

## Where the Contract Was Silent

The builder listed six choices, and all stand:
- A Guard effect's `times` repeats it, as damage's does.
- Nothing lands on a target already at 0 health, Guard included.
- A hit that does nothing still makes a Damaged event, since the header doesn't say otherwise.
- A card could hurt the caver, but the caver can't die or lose until Chapter 7 brings losing.
- Ending the turn is allowed whatever the Choice's other fields hold.
- `describe()` quotes ids, so no two states can read the same.

The third is the one worth a line in Chapter 7's contract brief, since the screen and the log will want to know whether a 0 is news.

## Playing It

The builder's own throwaway program clicked through a whole fight unseen and saved a picture after each step. As the report says, the first turn draws the five Pick Swings, the second the five Braces, and on the third the discard pile comes round again, so the Crawler dies on turn 3 at the earliest. The design's deck can win, which is what the contract's follow-up asked for. Committed as `b31d681`, "Play the first cards: Pick Swing and Brace".
