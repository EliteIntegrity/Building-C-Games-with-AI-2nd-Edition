# The Bot

`tools/bot` is a player in code. It plays whole runs with no window and no sound, faster than real time, through the flow, as a player's keys would, so that the game's balance can be measured, and crashes and runs that never end turn up by seed. It's a static library, `bot`, which the tests and the batch tool share, and it's never shipped. Its headers are included by this folder's name, as in `"bot/bot.h"`.

## What It Sees

The bot is given only what the screen shows a player, a `Sight`, from `sight.h`, and never the rules' state behind it. `see` in `see.h` makes one from the flow each frame, and nothing else of the world reaches the bot:

- **the screen that's up:** the title, the run, the cards, the pause screen or the run's end;
- **the caver:** where it is in the chamber, its size as drawn, and its health and most health as the HUD counts them, rounded up to whole numbers;
- **the lamp:** how far its light always reaches, its flicker at its least, since the flicker is drawn and the bot is held to what the screen always shows (decision 35);
- **the pick's reach:** how far the pick reaches from the caver's middle, as the faint arc around the caver shows it while the run is up, longer with each level of Long Haft. It's read from `pickArc` in `flow/arc.h`, the same function the look draws the arc with, so the two can't disagree. On the title and at the run's end, where no arc is drawn, it's 0;
- **the creatures the screen shows:** every crawler, elder and bat on the view, which follows the caver, that's in the light or near enough to it for its eyes to shine, out to 1.7 times the light's reach plus 36 pixels, as the look draws them, and a bat hanging still as soon as any of its ring is on the view. What shows is worked out by `flow/shown.h`, which the look draws by too, from the least the screen always shows: the light at the least its flicker gives, and the view without the 6 pixels each edge can jolt as it shakes. In the dark, where only the eyes show, a creature whose eyes are shut in a blink is seen where it was last seen, until the blink ends, as a person would remember it, and one never seen before the blink isn't seen at all. The eyes blink by the run's steps, not a clock. Each is its shape, where it is and its size as drawn, and for a bat, what it's seen doing: flying, hanging still with how much of its closing ring is left, swooping with the way its streak points, or fluttering after its swoop. Each has its id, as a person follows one creature by eye from screen to screen, so that two screens' sightings of it are known for one;
- **the sparks** on the view, which glow in the dark, and which are big;
- **the cards,** while they're up: the three upgrades on offer, and the levels taken of each, which the cards show beneath them.

The stalagmites, the wall, the lost cavers' lamps, the arc's aim and width, the crawlers' tints, the HUD's clock and level, and the banners are on the screen too, but the bot doesn't read them. A creature's health, speed, bite and wait, a bat's turn, the pick's readiness, the clock and what's due to come out of the dark are never on the screen, so the bot never sees them.

The check of borders holds it to that (see "Its Checks").

## Its Rules

Each step, `decide` in `bot.h` turns a sight into orders, a little after the sight came (see below): a press, if any, and the walking keys held, each -100, 0 or 100 across and down, as a player's keys give them. On the title it lights the lamp with Confirm, on the pause screen it goes on, on the cards it takes one with its key, and once the run has ended it presses nothing. In play, it walks by five rules, each a function with its numbers beside it in `bot.cpp`:

1. **dodge:** while a bat hangs still, walk across the line from it to the caver, where its swoop will come, on the side the other rules lean toward; while one swoops at the caver, walk off its line, on the side the caver is already on. This counts three times the rest together.
2. **keepClear:** walk away from every crawler within 110 pixels, the nearer the harder. Bats are left out, since only a swoop hurts.
3. **hunt:** with more than half its health and fewer than four crawlers close, walk at a bat fluttering within 90 pixels, or else at the nearest crawler within 200 pixels whose edge isn't yet 10 pixels inside the pick's reach, `kReachRoom`, as the arc shows the reach: 22 pixels at the starting reach of 32, and 41.2 with all four levels of Long Haft. So a longer reach leaves the crawlers farther off, and until Long Haft is taken, the bot plays exactly as it did with the fixed 22 before. Hunting takes the place of keeping clear.
4. **gather:** with no crawler's edge within 45 pixels, walk toward the nearest spark within 260.
5. **homeward:** past 500 pixels from the middle of the chamber, walk back toward it, harder the farther out, so the caver never wanders to the wall.

The ways are added up, and `keysFor` holds the keys that go the nearest of their eight ways to the sum. For the cards, `chooseCard` takes the first rule that applies:

1. **lean:** take the upgrade the bot leans toward whenever it's offered, and never take one it leans from;
2. **mend:** at half its health or less, take Field Dressing, or else Stout Heart;
3. **fewest:** take the upgrade it has the fewest levels of, the leftmost of any that tie. The rules draw the offer at random, so the leftmost is a random one.

**It reacts as a person does,** late, but later to a surprise than to what it's watching (decision 32). `Bot`, in `bot.h`, keeps the screens it has seen, and each step acts on the one from `kSwarmSteps`, 12 steps or a tenth of a second, ago, doing nothing until it has seen that many, since a person follows the caver, the swarm and the sparks closely. But a bat hanging still or swooping it sees only as it was `kReactionSteps`, 30 steps or a quarter of a second, ago, as `metLate` puts the two screens together, since a bat's tell is a surprise, and a person's reaction to one takes that long. `metLate` shows each bat once, by its id: where the newer screen shows it in its turn, as the older one showed that same bat, or not at all; and otherwise as the newer screen shows it, so a bat seen fluttering away, spent, isn't still dodged as it swooped (decision 35). So it can't step aside the moment a bat begins to hang still, as no person can. Change either and play a batch to see what it does: with both 0, it acts on each screen as it comes, and with both 30, it's the bot before the first balance runs, which walked into crowds it saw too late and won 63 runs in 500. The cards ignore presses for 0.4 seconds, longer than either, so a press meant for one offer never takes a card from the next.

The bot keeps no clock and no chance of its own, and remembers only the screens it has yet to act on, and, through `see`, where a creature whose eyes are shut in a blink was last seen, so the same screens always give the same orders, and a run it plays is a record like any other, which replays to the same fingerprint. It plays by plain arithmetic and square roots only, as the rules do, so it gives the same commands on every build.

## Its Files

- `sight.h`: what the bot sees, as plain data.
- `see.h` and `see.cpp`: `see` and `seeWorld`, which make a sight from the flow, or from a world on a screen, by `flow/shown.h`, given the last sight for the eyes shut in a blink, with nothing else of the world passed on.
- `bot.h` and `bot.cpp`: the bot's rules, `decide`, the five walking rules, `keysFor` and `chooseCard`; `Lean`, which way it leans when the cards come; and `Bot`, which acts on each screen `kSwarmSteps` late, and on a bat's turn `kReactionSteps` late, as `metLate` puts them together.
- `batch.h` and `batch.cpp`: runs played through the flow, a frame of one step's time at a time, by the bot or by one of the two it's measured against, one that stands still and one that walks by chance, taking the cards by the bot's rules or, as `randomCard` draws them, at random; what each run did, read from its events and the world as it ended; and the lines of the batch tool's summary.

The batch tool's own program is `tools/batch.cpp`, beside this folder.

## The Batch Tool

`batch.exe` plays a number of runs from a first seed, each to its end, and writes a summary, with a line for each run and a few at the end, and each run's record, which the replay tool replays. Run it from `windows-release`, since a ten-minute run takes it about four seconds there, and five in Node, as in:

```powershell
out\build\windows-release\batch.exe --runs 100 --first 1 --out C:\Temp\batch
out\build\windows-release\batch.exe --runs 100 --take quick_hands
out\build\windows-release\batch.exe --runs 100 --player still
out\build\windows-release\batch.exe --runs 500 --cards random
```

With `--cards random`, each card is drawn at random, keeping to any lean, as the design's aim for winning has it, from a stream of the run's seed in `batch.cpp`, outside the bot's rules, which may have no chance; without it, the cards are taken by the bot's rules. A card is drawn only for a press the cards take, once for each card taken, never for the presses they ignore while they rise, and never for a card a lean takes; it's drawn among the cards the lean allows, in one draw. If every card offered is the one leaned from, as can happen only once every other upgrade is at its most, the run must take it all the same, and its line says how many times. In Node, from the web's build, it's `out\build\web\batch.cmd` with the same words. A run's line says how it ended and when, with the clock's own steps, the level it reached, what hurt it most and the upgrades it took, as in `seed 7: fell at 6:12 (44690 steps), level 9, hurt most by pale crawlers, 61% of 88, took quick_hands 2, field_dressing 1`. Each record is written whole under a name of its own and given its name only once it's closed and found whole, before its run's line is written, so a record of its name is always whole. `--first` takes any 64-bit seed, `--runs` any count from 1 that doesn't run the seeds past the last there is, and `--about` prints the version and the upgrades' names, which the long job reads from its own copy of the tool. A run still going a minute past its time, or one that throws, is named by its seed, and the batch goes on. On Windows, a fault such as reading memory that isn't the program's is caught too, and named. In Node, where a throw isn't caught, a throw or a fault ends the tool, and its console's last line names the seed it was playing. The comment at the top of `tools/batch.cpp` says the rest.

## Working on It

- **What the bot sees is the screen's, not the rules'.** A rule that wants something more must find it on the screen first, and then it goes in `Sight` and in `seeWorld`, with a test in `tests/bot_sight_tests.cpp` that it's seen only where the screen shows it.
- **Each rule is a function with a test.** Change a rule's number beside it in `bot.cpp`, run its test, and play a batch to see what it does.
- **No chance, no clock, and no memory beyond the reaction** and the last sight, which `see` reads only for the eyes shut in a blink. The check of borders refuses base's random numbers, the clocks and `<random>` in the bot's rules, and any function that can give other answers on other builds anywhere in this folder. A player measured against the bot that needs chance, such as the one that walks by chance, draws it in `batch.cpp`, from a stream of the run's seed.
- **A bot's run changes no golden run.** It plays through the flow like a player, so the rules know nothing of it.

## Its Checks

- **The check of borders,** `tests/borders.cmake`, given this folder as `-D BOT=tools/bot`, fails when `sight.h` includes anything but base and the standard library; when `bot.h` or `bot.cpp` include anything but `bot/sight.h`, `flow/commands.h` and base; when either includes `base/rng.h`; when any file here includes more of the parts than the fronts of the flow, the rules and base; and when any breaks one of the rules' habits. A header of the game's is held to these whether its `#include` writes it in quotes or angle brackets. So the bot's rules can never be handed the world, or a chance of their own. Its planted faults are in `tests/borders/bot`.

## Its Tests

- `tests/bot_sight_tests.cpp`: what the bot sees, in worlds built by hand and on the flow's screens, the pick's reach as its arc shows it among them, the light at the least its flicker gives, a tell seen as soon as any of its ring is on the view, a crawler remembered through a blink, what the look would draw at every flicker and jolt at the edges, and that what the screen doesn't show changes nothing it sees or does.
- `tests/bot_tests.cpp`: each of the bot's rules, and its reaction, on screens built by hand, with hunting by the reach the arc shows, and a bat followed from its tell through its swoop to fluttering, seen once all the way.
- `tests/bot_play_tests.cpp`: the bot at play: its run replays to its own fingerprint, it outlasts standing still and walking by chance, it leans as it's told, its cards taken at random are drawn from the seed, and a run still going or crashing is named by its seed while the next plays on.
- CTest's `batch`, in `tests/batch.cmake`, has the batch tool play the bot's frozen run afresh, seed 64 with the cards taken at random, which steers, takes five cards and falls at 2:32, into a folder emptied first, and fails unless its summary, its record and the fingerprint its record replays to are those in `tests/batch/frozen`, in every build but `windows-asan`, which doesn't build it, Node's among them, so the same seed is played the same on Windows and in Node. A change that changes the bot's play on purpose freezes it again, as the top of `tests/batch.cmake` says, and says so. `batch-finds-faults` runs the check on a planted folder, and `batch-fails-on-nothing` on none.
