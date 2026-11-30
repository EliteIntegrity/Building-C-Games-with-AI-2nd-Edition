# The Rules

`src/rules` is the run itself: everything that decides what happens in a run, and nothing about how it looks or sounds. It's a plain C++ simulation. A run is made from a seed, advances in fixed steps of 1/120 second, never reads a clock, and reports what each step did as events, which the other parts read. The rules never call out to them. The same seed and the same calls make the same run, to the bit, on every build, which is what lets a run's record be a bug report.

## What It May Use

Only `base`, and the standard library. It doesn't link SDL, so an SDL include here fails to build.

The habits under "The Same Run on Every Build" in `docs/ARCHITECTURE.md` hold here and in base, and the check of borders and habits fails when one is broken: use base's `sine`, `cosine`, `arctangent` and `exponential`, from `base/steady.h`, never `<cmath>`'s; give each random draw a statement of its own; and use no `<random>`, no unordered container and no clock.

## Its Front

The other parts see only `run.h`, `world.h`, `events.h`, `tuning.h` and `record.h`. Those five and `systems.h` are in the contract, with the rules' tests, their helpers and the stored records, so they change only when a brief says so, and their lines in `tests/contract.txt` change with them.

## Where to Start Reading

1. `run.h`, the front, and `run.cpp`: the `Run` class, which owns the world, the numbers, the random streams and the phases, and the only class the other parts use.
2. `world.h`, the world as plain data, and `events.h`, what a step reports.
3. `systems.h`, which declares every system and sets out, in its last comment, the order of a step of play, and `step.cpp`, which runs them in that order.
4. Then the system you need, such as `crawlers.cpp`, beside its tests, such as `tests/rules_crawler_tests.cpp`.

`tuning.h` holds every number the design gives, each beside the design's words, so read it with `docs/DESIGN.md` open.

## Its Files

The front:

- `run.h` and `run.cpp`: the run, its phases (title, lighting, playing, falling, won and over), its fixed steps, the dev screen's commands, its record and its fingerprint.
- `world.h`: the world as plain data, from the chamber, the caver and the creatures to the lamp, the upgrades taken and the tally, with how far the chamber's wall stands along a way.
- `events.h`: the events a step reports, in the order things happened.
- `tuning.h`: every number the design gives, as one struct, so the balance tool can try changed copies side by side.
- `record.h` and `record.cpp`: a run's record, the game's version, `kGameVersion`, the seed and every call made on the run, and the record written as lines of text and read back.

Its own, which only the rules and the tests use:

- `systems.h`: the systems, each one kind of thing, and the play step that runs them in a fixed order.
- `measures.h`: the measures the systems share, such as times turned into steps, each creature's size, shove and spark, and raising an upgrade a level.
- `chamber.h` and `chamber.cpp`: laying the chamber out from its seed, and its rock, the stalagmites and the wall, as the systems meet it.
- `step.cpp`: `playStep`, a step of play, the one place the systems' order is written.

The systems, a file each:

- `caver.cpp`: `startingWorld`, `walkCaver`, `biteCaver` and `healCaver`, which start the caver, walk it as it's steered, hurt it and heal it with Second Wind.
- `pick.cpp`: `swingPick` and `burnCrawlers`, the pick and Hot Wick, the two things that hurt creatures.
- `lamp.cpp`: `lampReach`, how far the light reaches as the creatures know it.
- `crawlers.cpp`: `moveCrawlers`, the Pale and Elder Crawlers and the rings' rush.
- `bats.cpp`: `moveBats`, the Drip Bats' circling, tells, swoops and flutters.
- `spawning.cpp`: `bringCrawlers`, `bringRing`, `bringBats` and `mostBatsAt`, what comes out of the dark, and when.
- `loot.cpp`: `moveSparks`, `takeOil` and `sparksToNextLevel`, the sparks, the levels they buy and the lost cavers' oil.
- `upgrades.cpp`: `statsFor`, `drawOffer` and `takeCard`, what the levels make of the caver, the offer of three cards, and taking one.

`docs/MAP.md` gives each file's first comment, which says more.

## Working on It

- **A system takes the world, the numbers, its random stream and the event list,** or as few of them as it needs, so a test can build a small world by hand and run one system alone.
- **Random numbers come in streams of their own,** made from the run's seed: one for the chamber's layout, one for play and one for drips. The look and the sound keep their own, so nothing drawn or heard can change a run.
- **Keep a step's work small.** Whole runs are tens of thousands of steps, and Debug runs the rules several times slower than Release. In Debug, every `std::vector` makes a heap allocation as it's made, even an empty one, so a system mustn't make one on every step unless it needs it. The chamber's `Rock`, in `chamber.h`, holds none, and reads the chamber only when it's first asked something, for that reason. It finds the stalagmites near a body quickly because `layChamber` keeps them in order from left to right.
- **The fingerprint** hashes the world field by field, never as raw memory. A run hashes its chamber's wall and stalagmites once, as it lays them out, and each fingerprint takes in that hash, since nothing in play changes them. A job that lets play change them must hash them afresh in `Run::fingerprint`.
- **The dev screen's commands are calls on the run,** `setHealth`, `giveUpgrade` and `skipTo` in `run.h`, so the record keeps each as a line of its own, such as `skip 150`, and a replay makes it again. Each acts only in play, while no offer waits. A skip sets the clock a step short of its time, so that whatever comes then, such as a ring, comes in the next step.
- **The game's version** is `kGameVersion` in `record.h`, 0.6.0 since Wide Swing took bigger steps (decision 39), and 0.5.0 from the first balance runs until then. A change to the rules or the tuning that can change a replay changes it, so that an older record is refused with its clear message rather than replayed under rules it wasn't made with. A job that changes it changes the `version` line of every stored record, in `tests/records`, of the replay check's planted records, in `tests/replay/records`, and of the same run's, in `tests/same_run/records`. The record in `tests/old_records` is kept as it was made under 0.4.0, and `tests/replay_tool_tests.cpp` shows the replay tool refusing it.

## Its Tests

- `tests/rules_tests.cpp` tests the front: a run made from a seed, its stages, its steps, its record and its fingerprint. `tests/rules_dev_tests.cpp` tests the dev screen's commands on the run, and `tests/rules_golden_tests.cpp` replays the golden runs.
- Each system has a file of tests, such as `tests/rules_pick_tests.cpp`. The bats' tests are in four files and the chamber's in three, such as `tests/rules_bat_swoop_tests.cpp`, to keep each under 500 lines, and each set shares helpers of its own, in `tests/rules_bat_helpers.h` and `tests/rules_chamber_helpers.h`. All of them share the helpers in `tests/rules_worlds.h`.
- **A world built by hand** starts in a plain chamber: a round wall 1,050 pixels out, and no stalagmites or lost cavers, which a test adds with `addStalagmite` and `addLostCaver`. The tests measure how far a body is from the rock with their own `gapToRock`, never the rules' code, and find a walk through a chamber with `findWalk`.
- **A world built by hand has no Drip Bats,** and its first pair is due at 0:45, so a step of play in one set later than that brings a pair at once. The bats' tests add bats with `addBat`, which gives each a wait longer than any run, so that its turn comes only when a test sets its `turnIn`. `noCrawlers()` stops the rings as well as the steady crawlers, but not the bats, and `nothingComes()` stops the bats too. `bringRing` brings a ring every time it runs with the clock at a ring's time, so a test runs it once for each time on the clock, as play does.
- **The golden runs** are records kept in `tests/records`, each named after what it shows, such as `walk_in_circles.txt`, with the fingerprint its run must reach beside it in `walk_in_circles.fingerprint`, as 16 hexadecimal digits. A record with no fingerprint saved fails, and the test prints the fingerprint to save and the file to save it in; save it only once every other test passes. The replay tool prints the same fingerprint, as in `out\build\windows-debug\replay.exe tests\records\wander.txt`. A golden run can use the dev screen's calls, as `skip_to_the_first_ring.txt` uses a skip to reach the first ring without playing two and a half minutes of steps.
