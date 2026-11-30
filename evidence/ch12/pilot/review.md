# The Review, Chapter 12

19 November 2026. The lead's review, in the reader's place, of the builder's work in `builder-report.md`, against the contract committed as `ad5fe77`.

## The Quick Look and the Checks

No shared header, contract, document or data file changed in the builder's first pass. From a clean build of each preset, by `runs\checks.ps1`, with no warnings, CTest's four checks pass, the test program runs 301 test cases, and the golden record replays to `a3e1d7c3cb4d6575` in Debug and in Release.

## What Playing Found

The brief asked the builder to play each new foe with the starting deck and say whether it was fair. It played each by hand, seeing only what the screen shows, and ran 2,000 seeded fights against each with a simple player that sees only what a player sees. Three findings changed the game, at the first follow-up's word, with the director's OK to change the contract where it pinned them:
- **The Tunnel Worm's rule was a mistake.** The lead had added a burrow below half health, and the contract writer had warned that it could make the Worm burrow two turns running. Playing showed it did, nearly always, adding a turn and a half and no danger. The rule became a Crush, a danger the player sees coming, and the Worm's health went from 36 to 30. Its fight is now about three turns shorter, for the same health lost.
- **The Swarm Mother was too harsh.** At 60 health, she beat a player who swings first about a quarter of the time. At 50, that player wins 97.7%. A player who braces first still never wins, since her calls add Bats faster than a defensive starting deck can kill them, which suits a hard fight met later in a run.
- **Lash showed "Attack 6" and hit twice,** so a player braced for half of it. The `Intention` gained a hit count, a change to the shared `View.h`, and the screen says "hits twice".

The batches also found that every fight with the starting deck ends in the Bright, since its two Trim the Wicks add back the Light the lamp loses. That's for the balance chapters.

`FightDraw.cpp` is at 494 lines, so the next change to it must split it.

Committed as `a4da2b6`, the first build's own message for its Chapter 12.
