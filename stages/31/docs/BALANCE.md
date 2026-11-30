# Wickdown: The Balance

From Chapter 27, these are the rules for balancing the game by the numbers: the batches the bot plays, what's counted from them and how, how one card or one find is judged, how a change is tried without touching the game, and what counts as balanced. The bot is Chapter 26's, as `docs/BOT.md` gives it, and the numbers come only from what its batches write. This file is part of the contract, with the tests in `tests/contracts/Chapter27Tests.cpp` and `tests/contracts/Chapter27JudgeTests.cpp` and their helpers, and the run's tuning's starting finds in `src/rules/Tuning.h`, so it changes only with the owner's OK.

## The Batches

Every number is measured over seeds fixed here, so a number before a change and one after it are always over the same maps, and anyone can play them again:

- **The base batch:** `runner batch 10000 1 <folder>`, the first 10,000 seeds, with the game's data and no leanings. The targets are measured on it.
- **The judging seeds:** the first 2,000 seeds, from seed 1, on which each card and each find is judged, as below.
- **John's seeds:** each run of the owner's own, as "John's Seeds" says, played as a batch of one.

Each is played with the Release runner, or a copy of it, as "Trying a Change" says. A batch with a stopped run, stuck or endless, meets no target and judges nothing: its stopped runs are a finding of their own, each named by its seed, and each is looked at, as a fault in the game or the bot, before anything else.

## The Numbers

From Chapter 27, the runner counts a finished batch's numbers from its files:

```text
runner numbers <folder> [--data <folder>]
```

It reads the folder's `summary.txt`, its `runs.txt` and each run's record, and replays each record in the run's front, choice by choice, with the data in the folder `--data` names, or else the project's `data/`, which must be the data the batch was played with. Into the folder it writes `numbers.txt`, replacing any, and nothing else the runner says is the contract's. Each line ends with a line break, the last too, and each number is a whole number, counted over every run in `runs.txt`, in its order:

1. The lines of `summary.txt`, exactly as they are, so the numbers say what batch they count, its leanings among them.
2. `data <fingerprint>`: the data's fingerprint, as 16 hexadecimal digits in lower case.
3. **Where runs end:** `lost on <level> <n>`, for each level from 1 to 13, the boss's, in order: how many runs were lost on it, by the level on the run's line in `runs.txt`. How often runs win is in the summary.
4. **How long fights last and what they cost:** a line for each kind of fight in each zone, in this order: `fight upper`, `fight flooded`, `fight deep`, `hardFight upper`, `hardFight flooded`, `hardFight deep` and `boss deep`, each followed by `fights <n> won <n> turns <n> health <n> bright <n> dim <n> dark <n>`. A fight's kind is its place's, and its zone its level's, as `rules::zoneOf()` gives it, levels 1 to 4 the upper caves, 5 to 8 the flooded middle, and 9 and below the deep. A fight is counted as it ends, with its FightWon or FightLost, so a stopped run's last fight isn't. Fights is how many there were, and won how many of them were won. Turns is their turns added up, each fight's being the number of its last TurnStarted. Health is the health the hero lost in them, by their Damaged events at the hero, less the health healed, by their Healed events at the hero, so it can be below 0. Bright, dim and dark are how many of them ended at a Light of 4 or more, 1 to 3, and 0, by the fight's View as it ended.
5. **How often each kind of place comes up:** `place <kind> map <n> visited <n>`, for each kind, in this order: `fight`, `hardFight`, `discovery`, `trader`, `camp`, `cache` and `boss`. Map is how many places of that kind the runs' maps held, every place on each map, and visited how many of them the hero went down to, by each Path.
6. **The silver:** `silver start <n> earned <n> spent <n> end <n>`, the silver the runs started with, all the silver gained and all paid, by their SilverChanged events, and the silver they ended with, so the first and the second, less the third, is the fourth. Then `silver earned fight <n> hardFight <n> cache <n> discovery <n>`, what was gained, by the kind of the place the hero was at as it was; and `silver spent card <n> find <n> leave <n> discovery <n>`, what was paid, by the choice that paid it: a BuyCard, a BuyFind, a LeaveCard, or a discovery's Option.
7. **Each card:** `card <id> offered <n> taken <n> drawn <n> played <n> passed <n> runs <n> won <n>`, for every card in the catalog but the mended forms, in the catalog's order, by id. A mended form counts as the card it was mended from, wherever it's counted. A card is offered as the Leanings in `docs/BOT.md` have it: once for each place it's at among the cards a Reward phase offers, as the phase begins, after a fight or a discovery; once among a trader's cards, as the hero arrives; and once for each of a discovery's options with an AddCard outcome of it, as the discovery comes up. Taken is how often a TakeCard, a BuyCard, or an Option with an AddCard of it, took it. Drawn and played are its Drew and Played events in the fights. Passed is how often a turn was ended, by EndTurn, with it in the hand while a Play of it was legal, once for each copy, by the fight's `allowed()` just before. Runs is how many runs ended with it in the deck, and won how many of those were won.
8. **Each find:** `find <id> offered <n> taken <n> gained <n> runs <n> won <n>`, for every find in the catalog, in its order, by id. Offered is how often a trader laid it out, or it came up named in a discovery's GainFind outcome, and taken how often a BuyFind, or an Option with that outcome, took it. Gained is its FindGained events, from every place, and runs and won are as a card's, by the finds the run ended with, the broken too. A find the run started with is held, and none of these but runs and won counts it.
9. **The targets,** as "The Targets" says, each `yes` or `no`: `target wins`, `target losses` and `target decks`.

It counts nothing, writes no `numbers.txt`, and takes away any already there, so an old one can't pass for a new one, and exits with 1, saying why, on its errors, on a line of its own:

- when the folder has no `summary.txt`, as a batch that crashed has none: `<folder> holds no finished batch`, and what follows is its own;
- when `runs.txt` doesn't hold as many runs as the summary's first line says;
- and when a run's record isn't there, or doesn't replay to the hash on its line, with this data, as a batch played with other data doesn't: `Run <seed>'s record doesn't replay`, and what follows is its own.

From Part 5's review, it refuses these too, in the same way, each in these words, where `<folder>` is the folder as it was named:

- when the summary's next five lines, after its first, aren't its seeds and how many runs ended each way, as a batch writes them: `<folder>/summary.txt doesn't say its seeds and how its runs ended after its runs, as a batch writes it`;
- when `runs.txt` has a line with a seed bigger than a batch plays, 4294967295, which makes it no run's line: `<folder>/runs.txt has a line that isn't a run's: <the line>`;
- when `runs.txt` holds a seed on more than one line, since a batch plays each seed once: `<folder>/runs.txt holds seed <seed> more than once`;
- when `runs.txt` holds no runs: `<folder>/runs.txt holds no runs`;
- when the summary's seeds aren't those of the first and last lines of `runs.txt`: `<folder>/summary.txt says seeds <first> to <last>, and runs.txt's first and last runs are of seeds <seed> and <seed>`; or a line's seed isn't among them: `<folder>/runs.txt holds seed <seed>, which isn't one of its summary's seeds <first> to <last>`;
- when the summary's counts of each end aren't those of the lines of `runs.txt`: `<folder>/summary.txt says won <n>, lost <n>, stuck <n> and endless <n>, and runs.txt's lines say won <n>, lost <n>, stuck <n> and endless <n>`;
- and when a run's record replays to the hash on its line, but not to its end and level: won or lost as the line says, or, for `stuck` or `endless`, a run unfinished, on the line's level: `Run <seed>'s record doesn't replay: it ends <won, lost, or unfinished, in a fight or between fights,> on level <n>, and runs.txt says <its end> on level <n>`.

Otherwise it exits with 0. Each number above is one a reader can count again, with the same files, by replaying the records as the tests do.

## Judging One Card or One Find

The bot's own picks say more about its rules than about the cards, so a card is judged by two batches over the judging seeds, one in which the bot takes it whenever it's offered, `--take <card>`, against one in which it never does, `--never <card>`. A find is judged by runs that start with it, on a copy of the data whose `tuning.json` gives it as the starting finds, `"startingFinds": ["<find>"]`, against the same seeds with the data as it is.

From Chapter 27, `tuning.json` may give `startingFinds`, a list of the ids of finds in `finds.json`, in order, which `rules::RunTuning` keeps, and `rules::newRun()` starts the hero with, as `docs/DATA.md` says. Left out, it's none, as the design has it. Since the finds are in the tuning, they're in the data's fingerprint, so a batch played with the copy has records that replay with it, and only with it, as any run's do. Data that leaves it out, or gives it as `[]`, has the fingerprint it had before Chapter 27, so the golden records still replay, as the runner check holds them.

From Chapter 27, the runner judges two batches over the same seeds:

```text
runner compare <first folder> <second folder>
```

It reads each folder's `runs.txt`, alone, and refuses, exiting with 1, unless both hold the same seeds in the same order, saying `The two batches aren't of the same seeds, in the same order` on its errors. From Part 5's review, it refuses a `runs.txt` as `runner numbers` does too, even beside one just the same, saying which on its errors: one with a seed bigger than 4294967295, `<folder>/runs.txt has a line that isn't a run's: <the line>`; one with a seed on more than one line, `<folder>/runs.txt holds seed <seed> more than once`; and one with no runs, `<folder>/runs.txt holds no runs`. Otherwise it says exactly these lines on its output, and exits with 0:

```text
seeds <n>
won <the first's> <the second's>
only first <a>
only second <b>
verdict <better, worse, same or too few>
```

A run is won if its line's end is `won`, and every other end is not. Of the seeds, a is how many the first batch won and the second didn't, and b how many the second won and the first didn't. Only those seeds say anything about the difference, and if the change did nothing, each is as likely to go either way, so the difference means something when (b − a) × (b − a) is at least 4 × (a + b): two standard deviations, about 1 in 20 by chance, in whole numbers. The verdict is `better` when it does and b is more than a, `worse` when it does and a is more, and `same` when it doesn't. With fewer than 1,000 seeds, the verdict is `too few`, whatever the difference.

**How many runs a judgment needs.** Measured on 27 November 2026, with a throwaway runner that does as this file says: over the first 10,000 seeds, never taking the Heavy Hammer won 964, always taking it won 829, and only 377 seeds, 3.8% of them, went differently, 256 to 121, so `worse`. At that rate, a judgment on 1,000 seeds finds a difference of about 1.2 runs in 100, on 2,000 seeds about 0.9, and on 10,000 about 0.4. So no judgment is made on fewer than 1,000 seeds, and the judging seeds are the first 2,000, which finds a difference of about one run in a hundred, a tenth of the bot's 8.9% of wins; a difference that close to the line is judged again on the first 10,000. A card's or a find's judgment is its verdict with the `--never` batch, or the data as it is, first.

## John's Seeds

The bot also plays the seeds of the owner's own runs, from his playtests in the book's evidence, each as `runner batch 1 <seed> <folder>`, so its results sit beside his, on the same maps, with whatever data the game has now. His practice fights aren't runs, so only his runs are here, newest last:

| Seed | Playtest | His end | The bot's, measured on 28 November 2026 |
|---|---|---|---|
| 683113654 | The third, 26 November 2026, Chapter 19, his first whole run | Lost on level 13, after five fights won, with 15 cards and three finds, the Seep Flask among them | Won, on level 13, by Chapter 28's bot, with the third round's data and its fix to the bot, as before them |

His run was played with the data and the rules of its day, version 2, with a stand-in boss, so the map is his seed's, but what's met on it has changed since. Each new run of his that's saved goes in this table, with his end, in the same change as its evidence is named, and the bot's end beside it, played again whenever the data changes, as "After a Change" says.

## Trying a Change

A change is never tried on the game's data. Each is tried in a folder of its own, outside the project, such as one in the system's temporary folder, holding a copy of the data, a copy of the Release runner, and the batches it plays, so nothing the game builds or plays changes while it's tried, and the folder can be thrown away:

```powershell
$trial = "$env:TEMP\wickdown-trial\<name>"
New-Item -ItemType Directory -Force $trial
Copy-Item -Recurse data "$trial\data"
Copy-Item out\build\windows-release\runner.exe "$trial\runner.exe"
# Change $trial\data, then play before and after over the same seeds
& "$trial\runner.exe" batch 2000 1 "$trial\before"
& "$trial\runner.exe" batch 2000 1 "$trial\after" --data "$trial\data"
& "$trial\runner.exe" numbers "$trial\before"
& "$trial\runner.exe" numbers "$trial\after" --data "$trial\data"
& "$trial\runner.exe" compare "$trial\before" "$trial\after"
```

The copied runner still knows the project's `data/` as its own, so every command that plays or counts the changed data names it with `--data`, and the `data` line of each `numbers.txt` shows which data it was.

Each change is a proposal to the owner, who decides it: the question it answers, such as whether the Heavy Hammer is worth taking; the change, the fields and numbers before and after; and the numbers before and after, over the same seeds, the lines of `numbers.txt` that bear on the question and the verdict of `runner compare`, with the commands that made them. A change that answers no question isn't proposed.

Most changes are data, in the copy. A new rule, or a change to one, is code, and the owner's: it's proposed in words, with the numbers that show the need, and never tried by editing the rules. A change to the bot is the owner's too, since `docs/BOT.md` is a contract, as "The Bot Before the Game" says.

Once the owner decides a change, it goes into `data/` in a commit of its own, with its proposal in `docs/DECISIONS.md`, and the golden files are made again in the commit after it, as "After a Change" says.

## The Targets

The game is balanced, for the bot, when its base batch meets all three of the owner's targets, from decision 18 of the rework plan, and no card is better left untaken:

- **The bot wins between 1 run in 5 and 1 in 3,** both counted in: `target wins` is `yes` when the won runs times 5 are at least the runs, and times 3 at most the runs.
- **Runs that lose end mostly in the last third of the map,** levels 9 to 13, the deep and the boss: `target losses` is `yes` when the runs lost on those levels, times 2, are more than all the runs lost, by the `lost on` lines.
- **No card is in nearly every winning deck:** `target decks` is `yes` unless some card that isn't one of the starting deck's, which every run starts with, is in at least 9 of every 10 won runs' decks: its line's won times 10 is at least the batch's won runs times 9. With no run won, it's `yes`.
- **No card is better left untaken:** no card that can be offered, of the `common`, `uncommon` or `rare` rarity, is judged `worse` when taken, its `--take` batch against its `--never` batch, over the judging seeds, but where "The Bot Before the Game" says its batches judge the bot instead.

On 27 November 2026, with a throwaway runner, the base batch won 886 runs of 10,000, 8.9%, so `target wins` was `no`; of the 9,114 lost, 8,067 were lost on levels 9 to 13, 6,538 of them at the boss, so `target losses` was `yes`; and `target decks` was `yes`. No run was lost on level 6 or 12, the caches' and the camps'.

## The Bot Before the Game

The bot is a careful beginner, and its weaknesses are known, as Chapter 26's second check found: where no rule fits, it takes the first Choice, which in a fight ends the turn, and between fights takes nothing; it never plays a card for its Stamina or Shaken alone, and until Chapter 28's ready rule, in `docs/BOT.md`, never for its draws or darkening either; and it counts no perk, of a find or of Gear. So before any change to the game is proposed, the batches are read for which of the two the numbers show:

- **A card the bot never takes.** In the base batch measured on 27 November 2026, the bot's own picks never took 30 of the 70 cards that can be offered, such as every Gear card and the lamp work, since its rules take only an attack or a card that gives Guard. So the base batch's numbers say nothing of those cards, and only their judgments do.
- **A card the bot can't use.** A card's `passed` against its `played`, in its `--take` batch, shows whether the bot plays it when it can: a card passed at least as often as it's played is one the bot ends turns holding, so its verdict, and its share of winning decks, judge the bot, not the card, and no change to the card is proposed from them.
- **A find the bot can't count.** A find whose worth is a perk, or a moment the bot's rules don't weigh, is judged by its verdict alone, never by what the bot does with it.
- **A second player.** Where the numbers point at the game, but the card or the find is one the bot is weak with, the proposal waits for a run played by a fresh instance, a choice at a time through `runner show`, as the runner's README says, or by the owner, on the same seeds, and says what that run found beside the bot's numbers.
- **The bot's weakness is the owner's to fix,** in `docs/BOT.md`, as a proposal like any other, with the batches that show it, never worked round in the data, since data tuned to the bot's blind spots would be tuned for no player.

## The Questions Waiting

**Whether stalling pays.** The Seep Flask heals 1 health at the start of every turn, so a player can brace through a weak fight, stopping its hits, until the hero is back to full health, though the lamp burns down meanwhile, as the design means it to. From Chapter 27, `runner batch` takes `--stall`, once, after which its summary's last line is `stall`: in each fight, while the hero's health is below their most, as far as turn 30, `STALL_TURNS` in the tests, the runner hands the bot the legal Choices without the Plays of Attack cards, by the catalog's kind, so it blocks, readies and lights, but strikes only with Skills and Gear, and from turn 31, or at full health, it plays as ever. Stalling pays if, over the judging seeds, with a copy of the data that starts with the Seep Flask, the batch with `--stall` is judged `better` than the batch without it, or its fights of the `fight` kind cost less health. Measured on 27 November 2026, with a throwaway runner, over the first 10,000 seeds: starting with the Seep Flask, the bot won 2,277 runs, against 886 with the data as it is, `better`, 1,718 seeds to 327; with `--stall` as well, it won 116, `worse`, 6 seeds to 2,167; and with `--stall` and no Seep Flask, 7. So stalling as `--stall` does it doesn't pay, since the lamp burns to the Dark meanwhile, as the design means it to, and the question left is the Seep Flask itself, which more than doubles the bot's wins. Of the copy's runs, 2 were stopped as endless without `--stall`, and 8 with it: with the Seep Flask, some fights heal the hero as fast as they hurt, so they never end, which is a question for the owner before any verdict on the find.

**The placeholders.** Each of the run's numbers that the design leaves to the tuning, listed in `docs/DATA.md` with the number it has until then, is a question waiting for these runs, settled by a proposal like any other: `startingSilver`, `fightSilver` and `hardFightSilver`, by the silver lines, what the runs earn and what's left at the end; `commonPrice`, `uncommonPrice`, `rarePrice`, `findPrice` and `leavePrice`, by what's spent, and how often what traders lay out is taken; the place weights in `places`, by the `place` lines and where runs end; and the rarity weights in `rarities`, by the cards offered and taken. The design's own numbers change only as the owner decides, as a proposal like any other.

## After a Change

A change to the data, once it's committed, changes what the golden files hold, so they're made again with the new data, in a commit of their own, after the change's:

- **The golden records,** in `tests/records`, as the runner's README says: each fight's record, whose `data` line gets the new fingerprint, as `run-22.txt`'s does, or the runner refuses it, replayed with `runner replay`, and its hash saved again where it has changed, as `AGENTS.md` shows; and `run-22.txt`, made again by playing it as it was made if its choices are no longer allowed or no longer reach what it's there for. The records in `tests/records/old` keep their own data, and stay as they are. `RULES_VERSION` doesn't change, since a change to the data changes its fingerprint, the rules version's other part, instead.
- **The golden batch,** `tests/batches/seeds-1-10.txt`, and beside it, from Part 5's review, the golden line of seed 18190 with Limelight always taken, `tests/batches/limelight-18190.txt`, each made again with the Release runner, as `AGENTS.md` shows.
- **The run saved in a browser.** The browser check plays a new expedition in the page, through its first fight and two more places, takes the run's save from the page's storage and the hash its console said with it, and replays it with the runner to that hash, so with the new data it records the run again. With the web preset built and Emscripten set up, as `.\check.ps1` sets it up, and Edge installed, in this folder:

```powershell
node tests\CheckBrowser.mjs out\build\web\Wickdown `
    out\build\windows-debug\runner.exe out\build\web\browser_check
```

  Its browser-run.txt goes into `tests/records` as `browser-<seed>.txt`, named by the seed on its fourth line, and the hash the check says the runner replayed it to as `browser-<seed>.hash`, as "The Same Records" in `docs/SAME.md` says, in place of the browser's record before it. Until then the runner check fails on the old one, which is why it's made by hand, before `.\check.ps1` runs whole.
- **John's seeds,** played again, with the bot's ends in their table.

## How Fast

Measured on 27 November 2026, with a throwaway runner in the Release build, writing into the system's temporary folder: the base batch played in 190 seconds, 3,150 runs a minute, slower than `docs/BOT.md` measured into the build folder, and `runner numbers` counted it in 110 seconds more. So the base batch takes a few minutes, a judgment of a card about a minute and a half, and a judgment of each of the 70 cards that can be offered, 280,000 runs, about an hour and a half, which the builder's report measures again.

## What It's Judged By

1. **The numbers:** `runner numbers` writes `numbers.txt` as above, every number as the test counts it again from the same files, for a batch of the game's data, one played with a copy, one that leans, and batches put together from chosen runs; and refuses what it can't count.
2. **The judgment:** `runner compare` gives the lines above, at the edges of its test, and refuses batches of other seeds.
3. **The starting finds:** load from `tuning.json` in `docs/DATA.md`'s words, start every run, and leave the fingerprint of data without them as it was.
4. **Stalling:** a batch with `--stall` plays no Attack while the hero is hurt, as far as turn 30, and says so in its summary.
5. **John's seeds:** each plays, and its numbers count.
6. **The targets:** each is `yes` or `no` in `numbers.txt`, at the edges of each.

## The Tests

The contract's tests run in `tests`, on Windows, under AddressSanitizer and in Node alike, with this build's runner, in folders of their own in the build folder:

- `tests/contracts/Chapter27Tests.cpp`: `runner numbers` on a batch of the game's data, on one played with a copy that leans, and on batches put together from chosen runs, at the edges of each target; and what it refuses, a planted digit of a hash among them. John's seed.
- `tests/contracts/Chapter27JudgeTests.cpp`: `runner compare`, on batches made by hand, at the edges of its test; the starting finds, loaded, refused and played; and a batch that stalls.
- `tests/contracts/Chapter27Count.cpp`: the numbers counted again in the test, as "The Numbers" says.

Until the builder writes them, the runner has no `numbers` or `compare` command, and no `--stall`, the content loader refuses `startingFinds` as a field `tuning.json` doesn't have, and `rules::newRun()` starts the hero with no finds, so their cases fail, as they should.
