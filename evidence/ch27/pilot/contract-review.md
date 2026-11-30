# The Review of the Contract, Chapter 27

27 November 2026. The lead's review of the contract in `contract-report.md`, before it was committed, as decision 18 of `REWORK PLAN.md` has it.

- **The quick look:** the rules in `docs/BALANCE.md`; `runner numbers`, which counts a batch's numbers by replaying its records and says yes or no to each target; `runner compare`, a paired test in whole numbers that gives no verdict under 1,000 seeds; `--stall`, for the stalling question; and `startingFinds` in the tuning, so a find is judged by runs that start with it on a copy of the data, and the records still replay. Seven new cases, failing until their code exists.
- **The checks:** only the seven new cases fail, in Debug and in Node alike; every other check passes in all four presets, the web's among them.
- **Its proof:** throwaway code made all seven pass, and seven of nine planted mistakes were caught by the new cases and one by the runner check. The ninth, counting a passed card once per target, is too rare in the bot's play to catch, which the report says.
- **Contract files changed, with the owner's OK:** `Tuning.h`'s `startingFinds`, the `newRun()` comment in `Run.h`, `docs/DATA.md` and `docs/BOT.md`.
- **Its choices stand:** finds judged on a copy of the data; `--stall` given to the runner, so the bot is unchanged; "nearly every winning deck" as 9 in 10, starter cards aside; "mostly in the last third" as more than half on levels 9 to 13; a batch with a stuck or endless run judging nothing; and a card the bot passes as often as it plays in its take batch judging the bot, not the card.
- **What it measured already:** the bot won 886 of 10,000, short of the target of 1 in 5; 88% of losses come on levels 9 to 13; the bot never takes 30 of the 70 cards on offer; always taking Heavy Hammer did worse than never taking it; and starting with the Seep Flask lifted wins from 886 to 2,277, while stalling with it didn't pay.
- **The owner's word on the Seep Flask:** with it, some fights never end, since the hero heals as fast as he's hurt. That's the stalling the plan named, and as it says, the answer is a rule for long fights, not a change to one find. The balance rounds propose that rule.

Committed on `pilot` as `c60be56`.
