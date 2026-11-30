Write the contract for balancing Wickdown by the numbers: what the bot's batches measure, how one card or one find is judged, how a change is tried without touching the game, and what counts as balanced. The bot from Chapter 26 plays the runs, and the numbers come from what its batches write.

What the contract must settle:

- **The numbers.** How often runs win and where the others end; each card's pick rate, and how runs whose decks hold it do; the same for each find; how long fights last and what health they cost; how often each kind of place comes up; and the silver earned and spent. Say how each is counted from a batch's files, so a reader can count it again.
- **Judging one card or one find.** The bot's own picks say more about its rules than about the cards, so a card is judged by a batch where the bot takes it whenever it's offered, against one where it never does, over the same seeds, and a find by runs that start with it. Say how many runs a judgment needs before a difference means something.
- **John's seeds.** The bot also plays the seeds of John's own runs, from his playtests in the evidence, so its results sit beside his on the same maps.
- **Trying a change.** A change is tried on a copy of the data, with a copy of the runner, in a folder of their own, never on the game's data, until it's decided. Each change is a proposal with the question it answers and its numbers before and after, over the same seeds. Most changes are data; a new rule is code, and the owner's.
- **The targets,** as decision 18 of `REWORK PLAN.md` gives them: the bot wins between 1 run in 5 and 1 in 3; runs that lose end mostly in the last third of the map; and no card is in nearly every winning deck, or better left untaken. Say how each is measured.
- **The bot before the game.** Chapter 26's second check found that the bot's fallback, when no rule fits, takes the first Choice, which in this game ends the turn or takes nothing, and that it never plays a card for its draws, Stamina, Shaken or darkening alone, and counts no perk. So say how the balance runs tell the bot's weakness from the game's, before any change to the game is proposed.
- **The questions waiting:** whether stalling pays, since the Seep Flask lets a player brace through a weak fight to full health; and every number the data's builders left as a placeholder for these runs.
- **After a change.** The golden records, the golden batch and the run recorded in a browser are made again with the new data, in a commit of their own, and say how the browser's run is recorded again.

Later chapters build on these names, so your contract must use them: the rules in `docs/BALANCE.md`, and the tests in `tests/contracts/Chapter27Tests.cpp`, for whatever the game's own tests can reach, such as a tool that counts the numbers from a batch, each proved with a planted mistake. `AGENTS.md` is at its 200 lines and `docs/HANDOFF.md` at its 100, so anything you add to either means trimming it first.

As before, write the contract only, with no code behind it, and prove your tests with throwaway code and planted mistakes. Every earlier test must still compile and pass, on Windows and in Node.

When you're done, tell me what you wrote, what you chose that this brief didn't say, what you left for the builder, and anything you think the contract should settle but couldn't.
