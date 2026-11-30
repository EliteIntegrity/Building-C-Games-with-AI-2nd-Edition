# src/rules

## What It Does

The rules: a fight, and from Chapter 16 a whole run, in plain C++, in the
namespace `rules`. They take a Choice and give back Events and a View, as
`docs/ARCHITECTURE.md` says, and keep the record that replays them. The
vocabulary the data files are written in is here too, as shared headers:
the cards, effects, enemies, finds, statuses, triggers, perks, outcomes and
the map, and the catalog that holds them all.

A fight's rules are spread over a few files, so each rule is in one place.
`FightSteps.cpp` has the turns and the steps they're made of, the dev
screen's commands among them, `FightEffects.cpp` what each effect does,
calling enemies in among them, `Moments.cpp` whose triggers act at each
moment, and in what order, and `Plans.cpp` how each enemy plans its move as
the hero's turn starts: its rules, its pattern and its chances. Each moment
comes from one place in the steps, which `Moments.cpp` lists.
`StatusRules.cpp` has what each status does to a hit or a Guard, as the
part it adds, and how it changes as a turn ends, and `PerkRules.cpp` what
each perk changes, the Dark's extra damage included, as parts too.
`Amounts.cpp` puts them together into the parts a hit or a Guard is made
of, as `Part.h` says, which add up to what it comes to, for the steps and
for the numbers the intentions show, so each number is worked out once,
with its parts.

`TakeBack.cpp` has taking a card back: `apply()` keeps the fight as it was
before each choice made since the turn started, but for ending the turn,
which lets them all go, and `takeBack()` puts the last one back. It never
touches the random streams, since a choice that drew a number can't be
taken back.

`Describe.cpp` writes a fight as text, for `describe()` and the hash, and
writes Chapter 11's things only when a fight has them, an enemy's plan and
its rules used only while it has them, and never Chapter 14's parts, by and
id, so the golden records keep their hashes. It also writes each event as a
line, with its parts, for the runner and the dev screen.

An enemy called into a fight is added to the end of `FightState::enemies`,
which can move every enemy in memory. So the steps find an enemy by its
place each time, and never keep a reference to one across anything that
could call one in.

A run, from Chapter 16, is `Run.h`'s front: `RunSteps.cpp` makes each
choice, `RunAllows.cpp` says which are allowed, `RunOutcomes.cpp` carries
out what each place's outcomes do, `RunSetup.cpp` has the setups a run
starts from, and `Map.cpp` makes the map. `StarterFight.h` has the practice
fights' foes and decks, and `SavedFight.h` a fight as the game saves it,
as the runner's README says.

## What It May Use

Only the C++ standard library: no SDL, no files, no clock, and whole
numbers only, with no `float` or `double`, as the whole numbers check holds
it to. Everything else may use the rules' shared headers, as the include
check allows each part; only `game`, `runner` and the tests may include
the rest. The shared headers are listed by kind in
`tests/SharedHeaders.cmake`, and change only with the owner's OK.

## Where to Start Reading

Start with the fronts, `Fight.h` and then `Run.h`, and what they speak in:
`Choice.h`, `Event.h`, `View.h` and `RunView.h`. Then the vocabulary, beginning with
`Card.h`, `Effect.h` and `Enemy.h`, and `Catalog.h`, which holds it all.
For a fight's workings, read `FightSteps.h`, then `FightSteps.cpp`,
`FightEffects.cpp`, `Moments.cpp` and `Plans.cpp`; for its numbers,
`Part.h`, `Amounts.h`, `StatusRules.h` and `PerkRules.h`. For a run, read
`RunSteps.h`, then `RunSteps.cpp`. `Record.h` and `Hash.h` are how replays
stay exact, with `Rng.h`'s random numbers.

## Its Files

- `Allowed.cpp`: from Chapter 26, every choice a fight or a run allows
  now, each front's `allowed()`.
- `Amounts.cpp`: what an effect comes to, as Amounts.h says.
- `Amounts.h`: the parts of a hit and a Guard, worked out once.
- `CMakeLists.txt`: the rules' library.
- `Card.cpp`: whether a card is played at an enemy.
- `Card.h`: the vocabulary's cards. A shared header.
- `Catalog.cpp`: finding a definition in the catalog by its id.
- `Catalog.h`: the catalog, every definition by id. A shared header.
- `Choice.h`: the choices, each a short line of text. A shared header.
- `Describe.cpp`: a fight and its events as text.
- `Describe.h`: the events as text, for the hash, the runner and the dev
  screen.
- `Effect.h`: the vocabulary's effects. A shared header.
- `Enemy.cpp`: finding an enemy's move by its id.
- `Enemy.h`: the vocabulary's enemies. A shared header.
- `Event.h`: the events a fight or a run returns. A shared header.
- `Fight.cpp`: the front of a fight, carried out.
- `Fight.h`: the front of a fight. A shared header.
- `FightEffects.cpp`: what each effect does in a fight.
- `FightSteps.cpp`: the steps a fight is made of.
- `FightSteps.h`: the steps, as Fight makes them.
- `Find.h`: the vocabulary's finds. A shared header.
- `Hash.h`: the FNV-1a hash. A shared header.
- `Map.cpp`: making a run's map.
- `Map.h`: the vocabulary's map. A shared header.
- `Moments.cpp`: the moments of a fight, and whose triggers act at them.
- `Outcome.h`: the vocabulary's outcomes and encounters. A shared header.
- `Part.h`: the parts a number is made of. A shared header.
- `Perk.h`: the vocabulary's perks. A shared header.
- `PerkRules.cpp`: what each perk changes.
- `PerkRules.h`: the five perks' rules.
- `Plans.cpp`: how each enemy plans its move.
- `Record.cpp`: a record as text, written and read.
- `Record.h`: the record of a fight. A shared header.
- `Rng.cpp`: our own random numbers, drawn.
- `Rng.h`: our own random numbers, and the run's streams.
- `Run.cpp`: the front of a run, carried out.
- `Run.h`: the front of a run. A shared header.
- `RunAllows.cpp`: which choices a run allows.
- `RunOutcomes.cpp`: what each outcome does.
- `RunSetup.cpp`: the setups a run starts from, and a run as text.
- `RunSteps.cpp`: the steps of a run's choices.
- `RunSteps.h`: the rules a run's choices follow.
- `RunView.h`: from Chapter 26, what the caver can see of a run. A shared
  header, of the View's kind, so the bot may read it.
- `SavedFight.cpp`: a saved fight as text, written and read.
- `SavedFight.h`: a fight as the game saves it.
- `StarterFight.cpp`: the practice fights' foes, decks and setups.
- `StarterFight.h`: the practice fights.
- `Status.cpp`: a status's points.
- `Status.h`: the vocabulary's statuses. A shared header.
- `StatusRules.cpp`: what each status does.
- `StatusRules.h`: the five statuses' rules.
- `TakeBack.cpp`: taking back the last choice.
- `TakeBack.h`: from Chapter 31, why a take-back is refused, which
  Fight.h includes. A shared header.
- `Trigger.h`: the vocabulary's moments and triggers. A shared header.
- `Tuning.h`: the run's tuning. A shared header.
- `View.h`: what the caver can see. A shared header.
