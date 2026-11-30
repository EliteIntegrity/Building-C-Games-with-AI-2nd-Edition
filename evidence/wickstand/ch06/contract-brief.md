Write the contract for Wickstand's first playable slice: the caver, the Pale Crawlers, the pick, sparks, levels and the upgrades, the lamp's reach, and the run's end. A contract is the public part of the rules' headers, and the tests that say what the code behind them must do. Write the contract only, with no code behind the headers, since the next session writes that.

Read `docs/DESIGN.md`, `docs/ARCHITECTURE.md` and `docs/DECISIONS.md` first. This slice brings in, as the design gives them:
- the caver, walking as it's steered, with its health, and the moments after a hit when nothing can hurt it;
- Pale Crawlers coming out of the dark at the design's rates, crowding, and slowing in the light, and Elder Crawlers later in the run;
- the pick, which swings by itself at the nearest creature in reach, and hits everything in its arc;
- sparks, which the dead drop and the caver gathers, and the levels they buy;
- the offer of three upgrades at each level, the run held until one is chosen, and all eleven upgrades and Field Dressing;
- the lamp's reach, shrinking over the ten minutes;
- the fall, and the win at ten minutes.

Drip Bats, the rings of crawlers, glowcaps and the lost cavers' oil come in later chapters, so leave them out.

Later chapters build on these names, so your contract must use them:
- The run keeps its front in `rules/run.h`: `Run`, `Steer` and `Phase`, as the skeleton has them. It gains `offer()`, the three upgrades waiting to be chosen, if any, and `choose(place)`, which takes one of them.
- `rules/world.h` holds the world as plain data: the `caver`, the `crawlers`, the `sparks`, the `lamp` and the `level`. Every creature keeps one `id` for its whole life.
- `rules/events.h` gains `Swing`, `CreatureHurt`, `CreatureKilled`, `CaverHurt`, `SparkGathered`, `LevelUp`, `Fall` and `Win`, beside the skeleton's events.
- `rules/tuning.h` holds every number in this slice, each as the design gives it, beside the design's words.
- The upgrades are an `Upgrade` with ids in lowercase with underscores, from `quick_hands` to `second_wind`, and `field_dressing`.

Then write the tests. Each one quotes the design's sentence it checks, with real numbers, as the architecture's testing section says. Build small worlds by hand where you can, so that each test runs one system. Test the order a step does things in, wherever two things meet, such as a swing that kills two crawlers at once, or a level gained in the same step as a hit. Every earlier test must still compile and pass, and a record must still replay to its fingerprint.

When you're done, tell me what you wrote, what you chose that this brief didn't say, what you left for the builder, and anything you think the contract should settle but couldn't.
