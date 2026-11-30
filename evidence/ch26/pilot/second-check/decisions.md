# The Lead's Decisions on the Second Check, Chapter 26

27 November 2026, as decision 18 of `REWORK PLAN.md` has it.

Both of the first build's Chapter 26 tests pass on this game, so there's no rule to decide. Two things the check found are kept as they are, and one goes to Chapter 27:

1. **The order of the legal Choices** differs: this game's lists put ending the turn first in a fight, and what changes least first between fights, as `docs/BOT.md` fixes them. Neither order is wrong, so this game's is kept.
2. **The first build's include check** doesn't know this game's `rules/RunView.h`, a different name for the same kind of header. Kept.
3. **For Chapter 27:** when none of the bot's rules applies, it takes the first Choice in its list, which in this game's order ends the turn or takes nothing. Given the first build's order, the bot reaches deeper and wins three runs of twenty instead of one. So part of the bot's low win rate may be its fallback, not the game's balance, and the balance brief must look at the bot's fallback before it changes the game.

Committed as `fffcad9`.
