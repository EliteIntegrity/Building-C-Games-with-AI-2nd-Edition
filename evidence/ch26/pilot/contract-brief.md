Write the contract for a bot that plays Wickdown: a player in code that plays thousands of runs with no window, so that crashes, places the game can't get out of, and fights that never end turn up by seed while nobody watches, and so that the balance can be measured in the next chapter.

What the contract must settle:

- **What the bot sees.** Only what a player sees: the fight's View and the run's, and the catalog of cards, enemies and finds, never the state behind them, as the screens see it. The include check must make sure. `RunView` sits in a header the bot may not include today, as Chapter 16's contract report noted, so settle where the bot reads a run from.
- **What the bot does.** It picks one of the legal Choices its caller gives it, and the list is never empty. The same View gives the same Choice, since it keeps nothing between Choices and uses no clock and no chance of its own, so a bot's run is a record like any other and replays. It plays by plain rules of thumb, like a careful beginner: it blocks what's coming when it would hurt, hits the enemy nearest death, and takes cards that suit its deck, with no more than ten rules, each named, each with a test, and listed in the order it weighs them, so a reader can change one and see what it does. It plays better than Choices picked by chance, and better than always taking the first. And for the next chapter, it can lean: take a named card whenever it's offered, or never take it.
- **Batches.** The runner plays a number of runs from a first seed, with no window, on Windows and in Node, each run's seed being the first plus its place, so a batch can be split and joined. It writes a summary, a line for each run and each run's record, which replays. A run with no legal Choice, or a fight still going after 100 turns, is stopped and named, and the batch goes on. A crash leaves its seed. The batches run under AddressSanitizer too.
- **How fast.** Say how many runs a batch should play in a minute on this computer, measured, so the book can say how long a thousand take.

Later chapters build on these names, so your contract must use them: the rules in `docs/BOT.md`; the bot in `src/bot/Bot.h`, in namespace `bot`, with `chooseInFight()` and `chooseInRun()`, and `bot::Leanings` for the next chapter; and the tests in `tests/contracts/Chapter26Tests.cpp`. The bot must pass the `same_order` check, and every test must keep the same counts in Node as on Windows, as `docs/SAME.md` says.

`AGENTS.md` is at its 200 lines and `docs/HANDOFF.md` at its 100, so anything you add to either means trimming it first, without losing a rule.

As before, write the contract only, with no code behind the headers, and prove your tests with throwaway code and planted mistakes. Every earlier test must still compile and pass, on Windows and in Node.

When you're done, tell me what you wrote, what you chose that this brief didn't say, what you left for the builder, and anything you think the contract should settle but couldn't.
