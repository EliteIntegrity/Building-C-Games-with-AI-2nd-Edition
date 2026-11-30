# Wickdown: The Bot

From Chapter 26, these are the rules for the bot, a player in code, and for the runner's batches, which play thousands of runs with it with no window, so that crashes, places the game can't get out of and fights that never end turn up by seed while nobody watches, and Chapter 27 can measure the balance. This file is part of the contract, with the bot's header, `src/bot/Bot.h`, and the tests in `tests/contracts/Chapter26Tests.cpp`, `tests/contracts/Chapter26RunTests.cpp`, `tests/contracts/Chapter26BatchTests.cpp`, from Chapter 28 `tests/contracts/Chapter28BotTests.cpp`, from Chapter 31 the bot's case in `tests/contracts/Chapter31Tests.cpp`, and their helpers, so it changes only with the owner's OK.

## What the Bot Sees

Only what a player sees: a fight's View, `rules::FightView` in `src/rules/View.h`; a run's View, `rules::RunView`; and the catalog, every card, enemy, find and discovery, since what's printed on them is no secret. Never the state behind a View, and never a front.

From Chapter 26, the run's View, with what it holds, `rules::RunPhase`, `rules::Ware`, `rules::Stock` and `rules::PlaceView`, is in a shared header of its own, `src/rules/RunView.h`, of the View's kind, beside the fight's, rather than in `src/rules/Run.h`, a front, which still includes it, so nothing that used it changes. The bot may include the Views, Choice and the vocabulary, and nothing else of the rules, so it reads a run from `src/rules/RunView.h`. The include check makes sure: a file in `src/bot` that includes `rules/Run.h`, `rules/Fight.h`, `rules/Record.h`, a header of the rules' own, such as `rules/Amounts.h`, or anything of another part, such as `content/Load.h`, fails it. From Chapter 26, `DARK_EXTRA_DAMAGE` is in `src/rules/View.h`, rather than in `src/rules/Fight.h`, since the bot counts it, and a player knows it.

## What the Bot Does

`bot::chooseInFight()` and `bot::chooseInRun()`, in `src/bot/Bot.h`, each pick one of the legal Choices its caller gives it, from a View and the catalog. The list is never empty. The caller makes it with the front's `allowed()`, new in Chapter 26: `rules::Fight::allowed()` and `rules::Run::allowed()` list every Choice `canApply()` allows now, but the dev screen's commands, each once, in the order `src/rules/Fight.h` and `src/rules/Run.h` give, so what takes nothing or changes least comes first: ending the turn, skipping the cards offered, resting, moving on.

In the Fight phase, the caller asks `bot::chooseInFight()` with the fight's View, `rules::Run::fight()`'s, and in every other phase `bot::chooseInRun()` with the run's.

**The bot never packs.** From Chapter 31, a Used-up card offered can go in the pack as a supply, as "Supplies" in `docs/DESIGN.md` says, with `rules::Choice::packCard()`. At an offer, the legal Choices are SkipCards, then each TakeCard, by place in the offer, and then each PackCard, by place in the offer, as `src/rules/Run.h` gives them, so every Choice that was there keeps its place in the list. No rule picks a PackCard, and the first Choice, which the bot falls back on, is SkipCards, which takes nothing. A PackCard takes no card into the deck, so the leanings never pick one either. So the bot carries no supplies, its fights have none, and every run it plays is the run it played before Chapter 31, which the golden batch, `tests/batches/seeds-1-10.txt`, holds it to.

The bot keeps nothing between Choices, and uses no clock and no chance of its own, so the same View, list and catalog give the same Choice, whatever it was asked before, and a run it plays is a record like any other, which replays to the same hash.

It plays by plain rules of thumb, like a careful beginner: ten of them, below, each with its name, `bot::Rule`, in the order it weighs them, `bot::RULES`, and each with a test. Each picks a Choice from the list, or none. The first that picks one decides, and where none does, the bot takes the first Choice in the list that takes no card it never takes, or the first, if every one does. Where a rule's picks tie, it takes the first of them in the list.

## How It Counts

The bot counts only what the View and the catalog show, as a beginner would, with the design's numbers, and no more: no perk, no trigger and nothing a card's other effects would change first.

- **A living enemy** has health above 0. **The enemy nearest death** is the living one with the least health and Guard added together, the leftmost of those tied.
- **An effect that holds** is one whose condition holds at the Light now, the View's: at its `light` in a fight, and in a run at the lamp's level, its `lamp`, the Light each fight starts at.
- **A card's hit on an enemy**: for each effect of the card that holds and is a Damage effect, aimed at the Chosen enemy, when the card is played at that enemy, at every enemy, or at a random one, when that enemy is the only one alive, each of its times deals its amount, plus the hero's Might, less `SHAKEN_LESS` if the hero is Shaken, plus `EXPOSED_MORE` if the enemy is Exposed, never less than 0; and the hit is all of that added up. A card played with `NO_TARGET` hits each living enemy its effects reach.
- **A card's harm on an enemy** is its hit on it, plus the points of Bleed it would give it: the amount times the times of each of its ApplyStatus effects of Bleed that holds, aimed at it as above.
- **A card's Guard** is, for each of its Guard effects that holds, aimed at Self or the Hero, its amount, plus the hero's Footing, times its times, added up. In a run, outside a fight, it's the same without Footing.
- **A card's damage**, in a run, is the amount times the times of each of its Damage effects that holds, whatever it's aimed at, added up.
- **What a card does to the Light**, from Part 5's review, as the owner decided, is counted all together: the Light now, with each of its ChangeLight effects that holds added, and each of its SetLight effects that holds setting it, in the card's order, with no bounds, so a card that gains 1 Light and loses 1 leaves it as it was. **A card raises the Light** if what it does leaves it above the Light now, as a ChangeLight effect that holds with an amount above 0 does, or a SetLight effect that holds with an amount above the Light, alone. So neither the ready rule's "for the Light" nor the light rule plays a card that gains 1 Light and loses 1, and two copies of one that draws a card can't take turns in the hand for ever; the runner's 1,000 choices in a turn, below, stay the backstop.
- **What's coming** is what the living enemies that will move, by their intentions' `acts`, would deal the hero: an Attack whose number shows, its number times its `hits`; an Attack whose number the Dim hides, and a move the Dark hides, the enemy's strongest attack, which is the most that any one of its Attack moves in the catalog deals, the amount times the times of each of its Damage effects added up, plus in the Dark `DARK_EXTRA_DAMAGE` for each of those hits; and a Guard move or a Trick, nothing.
- **Hurt** means health at most half the most health, as health times 2 is at most the most health; at a camp, health below two thirds of it, as health times 3 is below the most health times 2.
- **Cheapest** is the least cost, as the catalog gives it.
- From Chapter 28, **a card lowers the Light** if what it does to the Light leaves it below the Light now, as a ChangeLight effect that holds with an amount below 0 does, or a SetLight effect that holds with an amount below the Light, alone; and **it puts the lamp out** if it has a ChangeLight or a SetLight effect that holds, and what it does to the Light leaves it at 0 or below, as a SetLight effect that holds with an amount of 0 does, or a ChangeLight effect that holds whose amount is at most minus the Light, alone. From Part 5's review, each counts what the card does to the Light all together, as above.
- From Chapter 28, **a card is stronger in the Dark** if one of its effects has the condition `InDark`, whatever the Light now.
- From Chapter 28, **a card draws** if it has a Draw effect that holds, with an amount above 0. **There's a card to draw** while the draw pile holds at least one card, or, from the third balance round, as `docs/balance/round-3.md` proposed and the owner decided, the discard pile holds one that doesn't draw, so a card that draws is never played only to draw back another that does.
- From Chapter 28, **a Gear card acts as each turn starts** if it has a trigger at the moment `TurnStart`, as the catalog gives it, whatever its effects. A Gear card with only perks, or triggers at other moments, such as the Ear Trumpet, the Night Eyes or the Padded Harness, doesn't.
- From Chapter 28, **a starting card** is one whose rarity is `Starter`, as the catalog gives it; **the rarest** card is the one whose rarity is latest in `Common`, `Uncommon`, `Rare`; and **the dearest** is the one with the most cost.

## The Rules, in the Order It Weighs Them

A fight's rules, in `bot::chooseInFight()`:

1. **finish**: of the legal Plays, those whose card's hit on a living enemy it reaches is at least that enemy's health and Guard together, the cheapest. So an enemy that can die now does, before anything else.
2. **block**: if what's coming is more than the hero's Guard, of the legal Plays whose card's Guard is above 0, the one with the most Guard, then the cheapest.
3. **ready**: the first legal Play of a Gear card, or of a card with an ApplyStatus effect that holds, of Might or Footing, aimed at Self or the Hero. From Chapter 28, with none of those, the first of these, in this order, so the bot plays a card for its Light, its darkening and its draws, as the long job found it never did:
   - **for the Light:** while the Light is at most `BRIGHT_LIGHT`, so the lamp burning down would leave it in the Dim or the Dark, and no card in the hand is stronger in the Dark, of the legal Plays of a card that raises the Light, at the enemy nearest death or with `NO_TARGET`, the cheapest;
   - **for the Dark:** while the Light is above 0 and a card in the hand is stronger in the Dark, of the legal Plays of a card that puts the lamp out, the cheapest, but only when its cost and the least cost of a card in the hand that's stronger in the Dark are together at most the Stamina;
   - **for a draw:** while there's a card to draw, of the legal Plays of a card that draws and doesn't lower the Light, which costs 0 or less than the Stamina, so some is left for what it draws, at the enemy nearest death or with `NO_TARGET`, the cheapest.
4. **hit**: of the legal Plays at the enemy nearest death, or with `NO_TARGET`, whose card's harm on that enemy is above 0, the one with the most harm, then the cheapest.
5. **light**: while the Light is below `MAX_LIGHT`, the first legal Play of a card that raises the Light.

With none of them, the first Choice in the list, which in `rules::Fight::allowed()`'s is ending the turn. Each of a fight's rules plays a card that leaves the hand, or raises what it's counted against, so no turn the bot plays goes on for ever.

A run's rules, in `bot::chooseInRun()`:

6. **lean**: the leanings, as below: in the Reward phase, the first legal TakeCard of a card it takes; in the Trader phase, the first legal BuyCard of one; in the Discovery phase, the first legal Option with an AddCard outcome of one. From Chapter 27's first balance round, with none of those, the same of a Gear card, by the catalog's kind, as below, and from Chapter 28 only of a Gear card that acts as each turn starts.
7. **path**: in the Map phase, of the legal Paths, the one to the place whose kind comes first in this order: when hurt, Camp, Cache, Discovery, Trader, Fight, HardFight and Boss; otherwise, Fight, Cache, Discovery, Trader, Camp, HardFight and Boss; and last, a place whose kind the lamplight hides. A Path's place is the one at its column on the level below the hero's, in the View's map.
8. **suit**: in the Reward phase, the card that suits the deck: an attack when fewer than half the deck's cards are attacks, as the catalog gives their kinds, and otherwise a card that gives Guard. Of the legal TakeCards of an Attack whose damage is above 0, or of a card whose Guard is above 0, as suits, the one with the most damage, or the most Guard, then the cheapest. In the Trader phase, the first legal BuyFind, and with none, a legal BuyCard picked as a TakeCard is.
9. **camp**: in the Camp phase, Rest when hurt, at a camp; otherwise, from Chapter 28, of the legal Mends of a card that isn't a starting card, the one of the rarest card, then the dearest, then the first; with none, Trim, if it's legal; and with neither, the first legal Mend. Until Chapter 28 it took the first legal Mend, which in the deck's order was a starting card.
10. **option**: in the Discovery phase, the first legal Option, but when hurt, the first without a LoseHealth outcome.

With none of them, the first Choice in the list that takes no card it never takes, which in `rules::Run::allowed()`'s is the one that takes nothing.

## The Leanings

For Chapter 27, the bot can lean: `bot::Leanings` names the cards, by id, it takes whenever one is offered, its `take`, and those it never takes, its `never`. A card is offered in a reward's cards, a trader's cards, and a discovery's options, with an AddCard outcome. A card in both is never taken. So no rule, and not the first Choice either while there's another, takes a card it never takes: a TakeCard or a BuyCard of it, or an Option with an AddCard outcome of it. `Leanings{}`, the default, leans on nothing, and a fight's rules have none.

From Chapter 27's first balance round, as `docs/balance/round-1.md` proposed and the owner decided, the bot also takes every Gear card whenever one is offered, after any card its `take` names, and never one its `never` names: the lean rule's Gear. Its own picks never took one, since the suit rule takes only an attack or a card that gives Guard, so the numbers judged the bot, not the Gear. From Chapter 28, it takes only Gear that acts as each turn starts, since the long job found that taking the others cost it runs: never taking the Ear Trumpet won 4,775 of 20,000 runs, against 4,302 for its own picks, and never taking the Padded Harness 4,511. The others are still judged by their take batches, whose `--take` takes them whatever this rule says.

## The Batches

The runner plays a number of runs with the bot, with no window, on Windows and in Node, as `runner batch`:

```text
runner batch <runs> <first seed> <folder> [--take <card>]... [--never <card>]... [--data <folder>] [--stall]
```

- **The runs:** from 1 to 1,000,000 of them, each from the seed of the first plus its place, from 0, each a whole number from 0 to 4294967295, so a batch can be split and joined: the batch of 6 runs from seed 1 is the batch of 2 from seed 1 and then the batch of 4 from seed 3, line for line and record for record.
- **The data:** from the data folder `--data` names, or else the project's `data/`, as the runner's other commands load it. Data with problems is reported as they report it, and nothing is played.
- **The leanings:** each `--take` and `--never` names a card for `bot::Leanings`, in the order given, and a card the catalog doesn't have stops the batch before it starts, saying `The catalog has no card <card>` on a line of its own.
- **Each run** is the run the game starts from that seed, `rules::newRun()` with the data's tuning, its starting deck and health and its fingerprint, played by the bot, as "What the Bot Does" says, until it's won or lost, or stopped. From Chapter 27, a batch given `--stall` hands the bot the legal Choices of a fight without the Plays of Attack cards while the hero is hurt, as far as turn 30, as "The Questions Waiting" in `docs/BALANCE.md` says.
- **A run is stopped**, and the batch goes on, when it has no legal Choice, as stuck, or when it's in a fight still going as its turn `bot::MOST_TURNS` + 1, 101, starts, or in one of whose turns `bot::MOST_TURN_CHOICES`, 1,000, choices have been made, as endless. A stopped run is named on the runner's errors, on a line of its own that starts `Run <seed> was stopped`, and the runner exits with 1 once the batch is done, but 0 when every run was won or lost.

In the folder, which it makes if it isn't there, replacing any files of the same names:

- `runs.txt`: a line for each run, in the order of their seeds, each written as its run ends, so a crash loses none before it: `<seed> <end> <level> <hash>`, where end is `won`, `lost`, `stuck` or `endless`, level the hero's level as the run ended, from the run's View, and hash `rules::Run::hash()` as it ended, as 16 hexadecimal digits in lower case.
- `run-<seed>.txt`: each run's record, as `rules::Record::toText()` writes `rules::Run::record()`, stopped runs' too, which `runner run <record>`, given the same data, with `--data <folder>` for another folder, replays to the hash on its line.
- `summary.txt`: once the batch is done, exactly these lines, each ending with a line break: `runs <n>`, `seeds <first> to <last>`, `won <n>`, `lost <n>`, `stuck <n>`, `endless <n>`, and then `take <card>` for each `--take`, and `never <card>` for each `--never`, in the order given, and from Chapter 27, `stall` for `--stall`, which a batch may be given once, as `docs/BALANCE.md` says.
- `playing.txt`: as each run starts, its seed and a line break, alone, so a batch that crashed leaves the seed it crashed on there, whatever stopped it, and the batch from that seed plays it again. Once the batch is done, it's taken away.

On its output, last, the runner says how long the batch took and how fast that is, as `Played <n> runs in <ms> ms, <r> a minute`, with r the runs times 60,000 over the milliseconds, rounded down, counting at least 1 millisecond. Nothing else it says is the contract's.

For the contract's test of a crash, `--crash-at <seed>` stops the runner dead as the run with that seed starts, once `playing.txt` holds it, with `std::_Exit(3)`, writing nothing more, as a crash would.

**The same everywhere:** the bot is in the parts that decide a game, so the same-order check reads `src/bot`, as `docs/SAME.md` says, and the same batch gives the same lines in every preset. `tests/batches/seeds-1-10.txt` is the golden batch, the `runs.txt` of the batch of 10 runs from seed 1, which the builder makes with the Release runner once the bot plays, and which every preset's batch must match, Windows' three and the web's in Node, under AddressSanitizer too. When the bot or the rules change on purpose, it's made again, as the golden records are.

## How Fast

Measured on this computer on 27 November 2026, with a throwaway bot that plays by these rules and a throwaway batch command, in the Release build: `runner batch 1000 1 <folder>` played 1,000 runs in 2,315 ms, 25,917 a minute, and a batch of 10,000, writing 10,000 records into one folder, 16,269 a minute, in 37 seconds. So a batch should play at least 10,000 runs a minute in the Release build here, and a thousand in no more than 6 seconds, which the book can say; the builder's report gives what it measured, with the same command. The Debug build was about 11 times slower, 2,331 a minute over 100 runs, and AddressSanitizer's is slower still, so the tests play only small batches.

## What It's Judged By

1. **What it sees:** the include check passes with `src/bot` in it, and its own cases show it refusing the bot a front.
2. **The lists:** `rules::Fight::allowed()` and `rules::Run::allowed()` give every allowed Choice but the dev screen's commands, once each, in their order, in every phase.
3. **The rules:** each of the ten picks as it says, and the bot falls back as it says, with the leanings.
4. **A careful beginner:** over the same seeds, with the real data, the bot's runs go deeper than those of Choices picked at random, and of always the first Choice, and its runs are records that replay.
5. **The batches:** as above, on Windows, in Node and under AddressSanitizer, with the golden batch matched in every preset.
6. **How fast:** the builder's report gives the runs a minute, measured.

## The Tests

The contract's tests run in `tests`, on Windows, under AddressSanitizer and in Node alike:

- `tests/contracts/Chapter26Tests.cpp`: each rule, with Views made by hand and a catalog of made-up cards and enemies, so no tuning of the real data's numbers changes them; the fallback and the leanings; that the bot always picks from its list, and keeps nothing between Choices.
- `tests/contracts/Chapter26RunTests.cpp`: the fronts' `allowed()`; the include check's cases, on small trees of their own; and whole runs with the real data, played in the test itself, which replay, go deeper than chance and than the first Choice, and lean as they're told.
- `tests/contracts/Chapter26BatchTests.cpp`: `runner batch`, with this build's runner, in folders of its own in the build folder: its files, a batch split and joined, a fight that never ends, a crash, the leanings and what it refuses, and the golden batch.
- `tests/contracts/Chapter28BotTests.cpp`: from Chapter 28, the three rules it changed, ready, lean and camp, on Views made by hand with the made-up cards of `chapter28Catalog()`, which are Chapter 26's and a few more, and from the third balance round, a draw with only cards that draw left to shuffle in. Chapter 26's cases of every rule still hold, since none of theirs has a card to draw, or a card stronger in the Dark with one that puts the lamp out, and their camp's deck has no starting card.
- `tests/contracts/Chapter31Tests.cpp`: from Chapter 31, among the rules' cases of the supplies, the bot handed offers of the real data's cards with Used-up cards it could pack, as the run lists the legal Choices there, which takes a card or none, by its rules and its leanings, and never packs.

The ten rules keep their names and their order, so `bot::RULES` is as it was. When the builder changes them, the golden batch, `tests/batches/seeds-1-10.txt`, is made again, as above, and so are the golden files `docs/BALANCE.md` names under "After a Change" that the bot's play reaches.

Until the builder writes them, `src/bot/Bot.cpp` is a stand-in that takes the first Choice it's given, `rules::Fight::allowed()` and `rules::Run::allowed()` are stand-ins in `src/rules/Allowed.cpp` that allow nothing, and the runner has no `batch` command, so their cases fail, as they should.
