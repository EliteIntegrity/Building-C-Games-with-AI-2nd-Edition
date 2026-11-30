# The Bot

How the bot plays the game, what it may see, and how the runner plays it by the thousand. It's the owner's contract, from Chapter 26, and Chapter 27's balance runs read what it writes.

## What the Bot Sees

The bot is `src/bot`. It sees a fight or a run only through its View, with the catalog and the Choices its caller found legal. The include check makes sure, since the bot may include only the rules' shared headers for the View, the Choice and the vocabulary, as the table in `AGENTS.md` says.

The Views have a header of their own from this chapter, `src/rules/View.h`. From `src/rules/Fight.h` it takes `FightView`, `EnemyView`, `Intention` and `Visibility`, with the fight's fixed numbers. It holds `RunView` and `RunPhase` too, moved from `src/rules/Run.h`. Both fronts include it, so nothing that used them changes.

Reading the catalog is fair, as it is for the screens. What's printed on a card, or known about an enemy, is no secret. What the lamp hides isn't in the View at all, so the bot can't use it, as the design says.

## What the Bot Does

The bot's header, `src/bot/Bot.h`, has two functions. The first, `bot::chooseInFight()`, picks one of the legal Choices in a fight, from the fight's View. The second, `bot::chooseInRun()`, picks one between a run's fights, from the run's View. That's a passage, a card or none, a camp's choice, the trader's wares or a discovery's option.

- **It picks one of the Choices it's given.** Its caller finds them, and the list is never empty. Given only one, it picks that one.
- **The same View gives the same Choice.** The bot keeps nothing from one Choice to the next, and uses no clock and no chance. So a batch played twice gives the same runs.
- **It plays by rules of thumb, like a careful beginner.** It blocks what's coming when it would hurt, hits the enemy nearest death, and takes cards that suit its deck. From Chapter 27 it also goes first for an enemy that calls others in. At a camp where it doesn't rest, it trims the lamp when that's worth more than the best mend. It has no more than ten rules. Each has a name and a test of its own, and `src/bot/README.md` lists them in the order the bot weighs them, so a reader can change one and see what it does.
- **It can lean, for Chapter 27.** The leanings in `bot::Leanings` name a card the bot takes whenever it's offered and never leaves behind, and a card it never takes. So a batch can judge one card at a time. A card it's told to take is one it plays too, when playing it helps, so no card is judged while it sits unplayed in the hand.
- **It plays better than the simplest players.** Over the same seeds, it gets deeper into the cave than Choices picked by chance, and deeper than always taking the first legal Choice.

## The Legal Choices

The function `rules::legalChoices()` in `src/rules/Legal.h` gives every Choice a player could make now in a fight or a run, and no dev command. Each is one the front's `canApply()` allows, and they always come in the same order. In a fight, that's each card in the hand from the left, first with no target and then at each enemy from the left, and then ending the turn. Between fights, it's the order in which `ChoiceKind` lists their kinds, and within a kind from the first place in the map, the first card or the first option. In a run's fight they're the fight's. The order is fixed so that the simplest player, who always takes the first legal Choice, plays the same way whoever builds it. The runner and the tests use it, and give the bot what it returns.

## Batches

The runner plays the bot in batches, on Windows and in Node, with no window:

- **A batch is a number of runs from a first seed.** Both are given on the command line, with a folder for what the batch writes, and the bot's leanings, if any. Each run's seed is the first seed plus its place in the batch, so a batch can be split and joined again. The runner refuses a batch whose last seed would pass the largest one.
- **It writes three things in a folder of its own:** a summary, one line for each run, and each run's record. The summary says how many runs won, the level each of the others ended on, and how many turns the fights lasted, the winners' too. Each run's line says its seed, how it ended, the level it reached and its fights. Each record replays as any record does. The runner refuses a folder that already holds a batch, and deletes nothing.
- **A run that goes wrong is named, and the batch goes on.** A place where no Choice is allowed, a fight still going after 100 turns, or a run that has made 20,000 Choices stops that run. Its line says why, and its record ends where it stopped.
- **A crash leaves its seed.** The runner writes each run's line as the run ends, and names each run as it starts, so a crash shows which run it was. The batches run under AddressSanitizer too.
- **The runner writes its batches itself.** It's a tool for this computer, and it never runs in a page, so the saves check in `docs/PLATFORM.md` leaves it out.

## Playing by Hand

The runner shows a run as it stands at the end of a record: everything its View holds, in words, and the legal Choices, each as a record writes it. That includes the map's passages, whether a run that's over was won, and the run itself during a fight. Each card and enemy is shown with its name and its text from the catalog, and nothing the View doesn't hold is shown. The bot's own pick is shown only when it's asked for, so a person playing by hand isn't handed the bot's answer. Adding one of the Choices to the record, and showing it again, plays that Choice. That's how a person, or the AI player at the end of Chapter 26, plays one Choice at a time.

## What It's Judged By

- The contract's tests, in `tests/contracts/Chapter26Tests.cpp`: the bot picks only the Choices it's given, the same View gives it the same Choice, and over the same 20 seeds it gets deeper than the simplest players.
- The runner's checks: a batch played twice writes the same files, a stopped run's record replays to where it stopped, and a batch in Node writes what it writes on Windows.
- How long a batch of 10,000 runs takes in `windows-release`, measured and reported.
