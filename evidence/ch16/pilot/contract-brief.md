Write the contract for Chapter 16: the run. Until now the game has been one fight at a time. From this chapter, a run is the whole expedition: a map down through the cave, the places on it, and fights, rewards, camps, the trader, caches and discoveries, with health carried over from fight to fight, to the boss or a fall. A run is a second front beside the fight, built the same way, so that a test or the runner can play a whole run with no window. As before, write the contract only, with no code behind the headers, and change the data's format in `docs/DATA.md` to match. You work in this working copy alone, on the branch `run`, while two other builders work in theirs; the standing orders' table says what you may change.

Read `docs/DESIGN.md` first, and `docs/ARCHITECTURE.md`. Where the design is silent, the contract must decide, and say so:
- **The map:** five columns across the cave, and four passages drawn down through them that never cross, with the design's map rules on top: the first level all fights, a level of caches and a level of camps where the design puts them, no hard fights before the fourth level, and no passage with two camps or two traders in a row.
- **How often each kind of place comes up:** weights in the run's numbers.
- **Which enemies make each fight:** a new data file, `encounters.json`, listing the fights, hard fights and boss of each zone.
- **Mending:** each card names its mended form, another card in `cards.json` with a new rarity, `mended`, that's never offered as a reward.
- **The trader:** five cards and two finds, each sold once, and leaving a card behind, which can be bought once a visit.
- **Discoveries:** a new data file, `discoveries.json`, each with its choices and what each does, from a fixed list of outcomes.
- **The run's fights** are ordinary fights, made from the run's deck, health, finds and lamp, each with a seed made from the run's seed and its place.
- **Saving:** a run's record says it's a run on its first line, the game saves it after every choice, and loading replays it.

Later chapters build on these names, so your contract must use them:
- In a new `Map.h`: `PlaceKind`, `Zone`, `Place`, `Map` and `PlaceWeights`.
- In a new `Run.h`: `RunSetup`, `RunPhase`, `RunState`, `RunView` and `Run`, with `canApply()`, `apply()`, `state()`, `view()`, `fight()`, `events()`, `choices()` and `seed()`, as the fight's front has them.
- In a new `Outcome.h`: `OutcomeKind`, `Outcome`, `OptionDef`, `DiscoveryDef` and `EncounterDef`.
- In a new `Tuning.h`: `RunTuning`, the run's numbers, which `tuning.json` may give, each with the design's number when it's left out.
- The choices and events gain the run's own, added at the end, so the old ones keep their numbers.

Then write the tests, with real numbers: the map's rules over a thousand seeds; starting a run; its fights, rewards and boss; what each kind of place does; camps, the trader, caches and discoveries; the lamplight on the map; records and replays of whole runs; and the loader reading and refusing the new data. Earlier tests must still compile and pass, the golden records included.

When you're done, tell me what you wrote, what you chose that this brief didn't say, what you left for the builder, and anything you think the contract should settle but couldn't.
