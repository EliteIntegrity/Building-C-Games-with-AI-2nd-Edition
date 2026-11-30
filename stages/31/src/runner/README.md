# src/runner

## What It Does

The runner, `runner.exe`, plays fights without a window, through the same
front as the game, with the cards, enemies and finds from the data files,
and prints every event, or replays a saved fight or run, to its hash or as
far as it goes. From Chapter 26 it plays batches of runs with the bot, and
shows a run as a player sees it, and from Chapter 27 it counts a batch's
numbers and judges two batches against each other, as below. The runner check,
`tests/CheckRunner.cmake`, replays every golden record with it.

When a fight ends, the game saves it in a `saves` folder next to
`Wickdown.exe`, in a file named after the fight's foe and its seed, such as
`crawler-7.txt` or `bats-7.txt`, and the same for the worm and the mother.
The dev screen's Save button saves the record so far in the same folder,
in a file named after the foe, the seed and how many choices it holds, such
as `crawler-7-dev-12.txt`, so a bug found there comes with its replay. A
save is a `rules::SavedFight`: three lines that say how the fight began,
and then its record, just as `Record::toText()` writes it, which the shared
`Record.h` keeps as it was. From Chapter 14, the dev screen's commands are
lines of the record too: `give heavy_hammer` gives the hero that card,
`health 20` sets the hero's health to 20, and `health 5 0` sets the enemy
at place 0 to 5. From Part 5's review, the record says the data's
fingerprint on its `data` line, after its version, as a run's does:

```text
foe bats
deck every_card
finds glowstone
version 4
data d8bfc859b594fc32
seed 7
play 0 1
```

The foe is `crawler`, the Pale Crawler; `bats`, two Drip Bats; `worm`, the
Tunnel Worm; or `mother`, the Swarm Mother. The deck is `starting` or
`every_card`, and `finds` is followed by each find's id, or by nothing for
none. The game and the runner both make the fight from
`rules::starterFight()`, with the deck from the save and the starting deck
and health from `data/tuning.json`, so the runner can replay any fight the
game saves. A record on its own, such as the golden record, is a save that
doesn't say how its fight began, so the runner gives it the starting deck
and no find. The foe is the one named after the record, if one is, or else
the one the save says, or else the one the file's name starts with, as the
game names them. Told nothing, with a name that starts with no foe's, such
as `first_fight.txt`, it takes the Pale Crawler.

From Part 5's review, a fight is replayed only with the data it was played
with, as a run is, in `FightReplay.cpp`: one saved with other data files
is refused before any of its choices is made, saying both fingerprints, and
a record with no `data` line, as every fight saved before then has, says
nothing of its data, so it's refused too, saying so, since nothing says
what it would replay to. `runner replay` and `runner events` take the data
files' folder last, as `--data <folder>`, as `runner run` does, so a fight
saved before a retune replays with the data it was played with.

`runner replay` prints the fight's final hash, as 16 hexadecimal digits. A
fight the game saves as it ends is over, so if a save's choices run out
while its fight is still going, `runner replay` says so, prints no hash,
and exits with 1, as it does for the dev screen's record so far.
`runner events` replays any save as far as its choices go, prints every
event, with where each hit and Guard came from and its parts, and then the
hash, or that the fight is still going, and exits with 0 unless the fight
refuses a choice. With no command, the runner ends three turns of the
fight against the Pale Crawler from seed 7, with the starting deck and no
find, and prints every event, and `runner.exe bats`, `runner.exe worm` and
`runner.exe mother` do the same against the other foes. From Chapter 19,
it replays a run's save too, `run.txt`, as `RunReplay.h` says, and from
Chapter 26, `runner run <save> --data <folder>` replays it with the data
files in another folder, as a batch played with `--data` needs.

The golden records are in `tests/records`, each with its hash in the file
of the same name ending .hash, and the runner check replays every one of
them to its hash. It fails on a record with no hash, and a hash with no
record. `first_fight.txt` is the first fight, a record on its own, which
the contracts replay too. The others are saves, just as the game saves
them, with the starting deck and no find, one for each of the other foes,
so the replays cover chance and called enemies:

- `bats-1.txt`, won against two Drip Bats, where the first one's death
  gives the other 2 Might.
- `worm-1.txt`, won against the Tunnel Worm, whose chance picks Lash and
  then Crush, and whose rule acts once it's below half health.
- `mother-10.txt`, lost to the Swarm Mother, whose chance picks Sting and
  Shelter, which guards her Drip Bats too. She calls four times: twice two
  Drip Bats come, once none do, since five enemies are alive, and last two
  come after two of the others have died.
- From Chapter 22's review, `run-22.txt`, a run's record, from seed 22
  with the data files as they are, whose twenty choices go down to a
  fight, win it, take none of its cards, and come upon two discoveries,
  the second of which offers cards, so the run's own choices replay to a
  hash too. The runner check replays a record whose
  first line is `run` with `runner run`, as the game's `run.txt`.

From Part 5's review, each fight's record says the data's fingerprint, so
after a change to the data its `data` line gets the new one, as
`run-22.txt`'s does, before it's replayed to its hash.

In `tests/records/old` is `run-22-version-2.txt`, the same run's record as
version 2 of the rules saved it, kept to show that a record from an older
version is set aside, never replayed: the runner check and our own tests
both hold it to that. From Part 5's review, our own tests set aside
`run-22-version-3.txt`, as version 3 saved it, as the game does, and the
browser check leaves it in the page's run slot until a new expedition saves
over it. Beside them is `data-before-round-3`, the data files as they were
before Round 3's changes, and two records played with them, whose hashes
are beside them: `run-22-before-round-3.txt`, run-22 as these rules saved
it then, which the game and the runner refuse with the data as it is; and
`crawler-3-before-round-3.txt`, a practice fight that gives Double Jack,
which Round 3 made hit harder, and plays it, which the runner refuses with
the data as it is, saying so. Named with `--data`, the runner replays both
with the data they were played with, to their hashes.

When the rules change on purpose, `RULES_VERSION` goes up, and the records
are made again before their hashes: the first fight as its contract says,
and each of the others by playing a fight against its foe in the game until
it covers what the record is there for, and copying the save there. A new
golden record can be any fight the game saves. A run's record gets the new
version in its version line, if its choices are still allowed, and the one
made before is kept in `tests/records/old`. The commands that save each
hash are in `AGENTS.md`.

The book's Chapter 7 test keeps its own golden record in
`tests/book/records`, apart from ours: our first fight from seed 42, which
that test played and saved the first time it ran, with the hash in decimal,
as the book's test writes it. When `RULES_VERSION` goes up, delete both
files there and run `book_tests.exe` once to make them again.

From Chapter 26, `runner batch` plays runs with the bot, with no window,
as "The Batches" in `docs/BOT.md` says. These are its words, and two
batches of 1,000 runs from seed 1, the second leaning on the Heavy Hammer:

```text
runner batch <runs> <first seed> <folder> [--take <card>]... [--never <card>]... [--data <folder>] [--stall]
runner batch 1000 1 C:\Temp\batch
runner batch 1000 1 C:\Temp\hammer --take heavy_hammer
```

Each run is the one the game starts from its seed, played by the bot until
it's won or lost, or stopped, by `playByBot()` in `BotRun.h`, which stops a
fight as its turn 101 starts, or once 1,000 choices have been made in one
turn, and a run with no legal Choice. In the folder it writes `runs.txt`, a
line for each run as it ends, `<seed> <end> <level> <hash>`, each run's
record, `run-<seed>.txt`, which `runner run` replays to that hash,
`summary.txt` once it's done, and, as each run starts, `playing.txt` with
its seed, taken away once it's done, so a crash leaves the seed it crashed
on. A summary left by an earlier batch is taken away as a batch starts. It
says each stopped run on its errors, on a line that starts with the run's
seed, such as "Run 7 was stopped, endless: its fight reached turn 101", and
last how fast it played, and exits with 1 if any run was stopped. Words it
can't play, data with problems, and a card the catalog doesn't have are
refused before anything is played or written.
`--crash-at <seed>` is for the contract's test of a crash only. From
Chapter 27, `--stall`, given once, plays each run stalling, as "The
Questions Waiting" in `docs/BALANCE.md` says: in a fight, while the hero's
health is below their most, as far as turn 30, `STALL_TURNS` in
`BotRun.h`, the bot is handed the legal Choices without the Plays of Attack
cards, and its summary's last line is `stall`.

The golden batch, `tests/batches/seeds-1-10.txt`, is the `runs.txt` of
`runner batch 10 1` with the Release runner, which the contract's case holds
every preset's batch to. When the bot or the rules change on purpose, it's
made again, as `AGENTS.md` shows, as the golden records are.

From the end of Chapter 26, `runner show <record> [--data <folder>]`
replays a run's record, refusing what `runner run` refuses, and prints the
run as a player sees it at its end, so a fresh instance can play the game
through the runner a choice at a time. It reads the run through its Views
and the catalog alone, never its state: in a fight, your health, Guard,
Stamina, statuses, finds and Gear, the Light, each enemy with what it will
do as far as the lamp shows, your hand, each card with its place, and the
piles; between fights, your health, silver, lamp, finds and deck, each card
with its place, and on the map each level below you, each place with its
column, its kind, or ? beyond the lamplight, and the columns it leads to;
at a place, what it offers; and once the run is over, that it has ended,
and how. Each card, move, status and find is in the words the screens give
it, which from Chapter 28 are the words part's, `src/words`, so the show
copies none of them, and `tests/engine/ShowTests.cpp` holds it to the card
table's tips. From Chapter 28 too, under the lamp, a line for each change
the last choice made to the Light says what changed it, and why; each Mend
choice says what the mend makes, as `words::mendWords()` does, and from
Part 5's review so does a discovery's option that mends a card, as its
screen shows it, and a reward's why taking none can be right is the words
part's, `words::skipWords()`, as the reward's screen says it; and an
intention the lamp names says what its move does once the show's Field
Journal has seen it, a journal made from the record's own fights, choice
by choice, as `docs/JOURNAL.md` says. Last come the choices
`rules::Run::allowed()` gives, each on a line that starts with the line the
record writes for it, so adding that line to the record makes the choice,
and then what it does:

```text
Your choices, each the line to add to the record to make it, and what it does
  end             End your turn.
  play 0 0        Play Pick Swing at the left Drip Bat.
  play 1          Play Brace.
```

A new run's record is the four lines a run's starts with, `run`, its
version, its data's fingerprint and its seed, as the first four of the
`run-<seed>.txt` that `runner batch 1 <seed> <folder>` writes.

From Chapter 27, the runner counts a finished batch's numbers, and judges
two batches over the same seeds, as `docs/BALANCE.md` says:

```text
runner numbers <folder> [--data <folder>]
runner compare <first folder> <second folder>
runner numbers C:\Temp\hammer
runner compare C:\Temp\never C:\Temp\take
```

`runner numbers` reads the folder's `summary.txt`, its `runs.txt` and each
run's record, replays each record in the run's front, choice by choice, with
the data `--data` names, which must be the data the batch was played with,
and writes `numbers.txt` there: the summary, the data's fingerprint, where
runs end, each kind of fight in each zone, the places, the silver, each
card, each find, and the three targets, as "The Numbers" says. It takes away
any `numbers.txt` first, so on its errors it leaves none: a folder with no
`summary.txt`, which "holds no finished batch", a `runs.txt` with a line
that isn't a run's or not as many runs as the summary says, and a record
that isn't there or doesn't replay to its line's hash, which it names, as
"Run 7's record doesn't replay", and says why. From Part 5's review, it
refuses too a summary whose seeds, from the first line's to the last's, or
whose counts of each end, don't match the lines of `runs.txt`, and a record
that doesn't replay to its line's end and level: won or lost as the line
says, or, for `stuck` or `endless`, a run unfinished. A batch with a
stopped run is counted, but its fight that never ended costs nothing, and
every target is `no`, as "The Batches" in `docs/BALANCE.md` says. Its last
line says how fast it counted. `Tally.h` is what it counts, run by run,
`Tally.cpp` counts each run's choices and events, through the run's View,
its events and its fight's View alone, never its state, as the views check
holds the runner to, and `TallyLines.cpp` writes the lines. The decks
target leaves out the cards of the tuning's starting deck, whatever their
rarity.

`runner compare` reads each folder's `runs.txt` alone, refuses batches that
aren't of the same seeds in the same order, and otherwise says five lines,
from `seeds` to `verdict`, which is `better`, `worse`, `same`, or with fewer
than 1,000 seeds, `too few`. Both commands read `runs.txt` with
`RunsFile.h`, which from Part 5's review refuses one with no runs, a seed
on more than one line, or a seed bigger than a batch plays, 4294967295. Our
own cases of what they refuse, beside the contract's, are in
`tests/engine/BalanceTests.cpp`.

From Chapter 30, as `docs/SHIP.md` says, `runner crash <crash log>`
replays the record a crash log the game left holds, crash.txt or
last-crash.txt in the saves folder: it says a line of its own from the
log, as in "A crash in Wickdown 1.0.0, at seed 22: <error>",
and then shows a run's record so far as `runner show` does, or a practice
fight's events as `runner events` does, exiting as they do; with nothing
in play, it says so, and exits with 0. A file whose first line isn't
`crash` it refuses, saying so, and exits with 1. `CrashLog.h` reads the
log, a copy whose lines end with "\r\n" too, and `--data <folder>` names
other data, as for the show. From Part 6's review, it refuses, with 1, a
log whose seed or data line isn't its record's, saying so, and before the
replay says that the record ends at the last choice made before the
error, and which, as in "The record ends at the last choice made before
the error, choice 12", or that it ends as it began, before any choice.
Our own cases, beside the contract's, are in
`tests/engine/RunnerCheckTests.cpp` and, from Part 6's review,
`tests/engine/CrashReplayTests.cpp`.

## What It May Use

`rules`, `content`, the bot and, from Chapter 28, the words part, and
from Chapter 30 the game's version, `game/Version.h`, as the include check
allows. No SDL and no screens, so it's a console program
that runs anywhere the tests do.

## Where to Start Reading

`main.cpp`, which reads the command and plays or replays the fight, then
`RunReplay.h` and `RunReplay.cpp`, which replay a run. What it replays is
`rules/SavedFight.h` and `rules/Record.h`. From Chapter 26, `Batch.h` and
`Batch.cpp` are the batch command, `BotRun.h` and `BotRun.cpp` a run the
bot plays, and `Data.h` and `Data.cpp` the data files, as every command
loads them. From the end of Chapter 26, `Show.h` and `Show.cpp` are the
show command, and `ShowChoices.h` the choices it lists, in the words of
`src/words/Words.h`. From Chapter 27, `Numbers.h` and `Numbers.cpp`
are the numbers command, `Tally.h` what it counts, `Compare.h` and
`Compare.cpp` the compare command, and `RunsFile.h` how both read runs.txt.
From Chapter 30, `CrashLog.h` reads a crash log for the crash command.

## Its Files

- `Batch.cpp`: the batch command, carried out.
- `Batch.h`: the batch command, from Chapter 26.
- `BotRun.cpp`: a run played by the bot, carried out.
- `BotRun.h`: a run played by the bot, as a batch plays each one.
- `CMakeLists.txt`: the runner program, `runner.exe`.
- `Compare.cpp`: the compare command, carried out.
- `Compare.h`: the compare command, from Chapter 27.
- `CrashLog.cpp`: a crash log read back, carried out.
- `CrashLog.h`: from Chapter 30, a crash log read back, for the crash
  command.
- `Data.cpp`: loading the data files, and saying their problems.
- `Data.h`: loading the data files, from data/ or another folder.
- `FightReplay.cpp`: a saved fight replayed, carried out.
- `FightReplay.h`: from Part 5's review, a saved fight replayed with the
  data it was played with.
- `Numbers.cpp`: the numbers command, carried out.
- `Numbers.h`: the numbers command, from Chapter 27.
- `RunReplay.cpp`: replaying a run's save.
- `RunReplay.h`: replaying a run's save, for the show command too.
- `RunsFile.cpp`: reading a batch's runs.txt back.
- `RunsFile.h`: a batch's runs.txt read back, for numbers and compare.
- `Show.cpp`: the show command, carried out.
- `Show.h`: the show command, a run as a player sees it.
- `ShowChoices.cpp`: the choices the show command lists, carried out.
- `ShowChoices.h`: the choices it lists, each as the record writes it.
- `Tally.cpp`: a batch's numbers counted, run by run.
- `Tally.h`: what the numbers command counts of a batch.
- `TallyLines.cpp`: the counted numbers written as numbers.txt's lines.
- `main.cpp`: the runner's commands.
