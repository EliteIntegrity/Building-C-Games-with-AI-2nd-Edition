# The Lead's Decisions on the Second Check, Chapter 23

27 November 2026, made while John slept, at his word: "make decisions for me".

Of the first build's 7 Chapter 23 tests, 4 pass and 3 fail once each, marked as expected. All three are rules where the games differ, and in each `docs/PLATFORM.md`, this game's contract, sides with this game, so all three are kept as ours:

1. **The title's Quit.** The first build's title has a Quit button on Windows. This game's has none, since Escape quits, and Windows plays as it did.
2. **Full screen at the start.** The first build starts filling the screen. This game starts in its window, as it did before Chapter 23. With the start flipped, all five of the test's checks passed, so the button does its work.
3. **The title's sound before the first click.** The first build's title tells its sound the Light as it opens. This game's screens never set their own mood, since the game does, and the title tells the sound nothing until the click. Kept as an expected failure rather than skipped, as the second check chose, so the test's other eight checks still run.

Committed as `c56a3b8`.
