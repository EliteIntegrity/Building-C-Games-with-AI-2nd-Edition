Write the contract for Chapter 12: smarter enemies. Until now an enemy has cycled through its pattern. From this chapter, each enemy plans its move as the hero's turn starts, and its intention shows the move it has planned. Tougher enemies sometimes choose by chance, some make one special move when something happens, and one calls others into the fight. As before, write the contract only, with no code behind the headers, and change the data's format in `docs/DATA.md` to match.

First, copy two files from the book's repository, `contracts/ch12/src/rules`, into `src/rules` as they are: `Rng.h` and `Rng.cpp`. They're the book's random numbers, now with `pick()`, which picks a place in a list of weights, so that every reader's enemies choose the same moves from the same seed. Use them, and don't change them.

Then read `docs/DESIGN.md`, including its new paragraph on tougher enemies choosing by chance. This chapter brings in, as the design gives them:
- plans: each enemy plans its move as the hero's turn starts, and keeps it until it moves;
- chances, which a pattern names as it names a move, each a list of moves with weights, picked from the Fights stream when the pattern reaches it;
- rules, which make a move once, the first time a condition holds as the enemy plans: below half health, alone, or in the Dark;
- calling: an effect that brings enemies into the fight at the right-hand end, with a limit on how many can be alive at once;
- the Tunnel Worm and the Swarm Mother, in the data.

Later chapters build on these names, so your contract must use them:
- In `Enemy.h`: a `Pick` (a move's id and its weight), a `ChanceDef` (its id and its picks), `When` (HealthBelowHalf, Alone, InDark) and a `RuleDef` (when, and the move or chance it makes). An enemy's definition gains its `chances` and `rules`.
- Effects gain `Summon`, with the effect's `enemy`, the id of what it calls.
- An enemy in a fight knows its `planned` move's id, empty when it won't move: when it's dead, or arrived after the turn began.
- The `Intention` gains `acts`, whether the enemy will move at all, which shows whatever the Light, since the player can see both.
- `MOST_ENEMIES` names how many can be alive at once, and the events gain `Arrived`, added at the end.
- In the data, an enemy's `chances` and `rules`, and the `summon` effect, named as the rules name them.

Then write the tests, with real numbers: `pick()`'s exact places from a seed, which every reader's copy must give; plans made, shown and kept; chances that repeat from a seed and never touch the shuffles; each rule, and that it acts only once; calling, the limit, and what a newly arrived enemy plans; the two new enemies as the design gives them; and the loader reading and refusing every new field. Wherever these meet the statuses, the Dark or the moments, test the meeting. Earlier tests must still compile and pass, the golden records included.

When you're done, tell me what you wrote, what you chose that this brief didn't say, what you left for the builder, and anything you think the contract should settle but couldn't.
