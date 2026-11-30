# The Look

`src/look` draws each frame from the flow and the run, without changing either: the lit cave, the creatures, the effects that exist only on screen, the HUD, the cards and the screens, all from the art's pictures and in the game's own font. Nothing it does can change a run, so it may use `<cmath>` freely, and it keeps its own random numbers for its effects and the floor's dressing.

## What It May Use

The flow, the rules, the art and base, and SDL, which only it and the app may use.

## Its Front

`look.h`, the `Look` class the app makes and calls once a frame, and `words.h`, every word the player reads. Neither is in the contract. The art's front, `src/art/art.h`, which the look draws from, is.

## Where to Start Reading

1. `look.h`: the `Look` class. It's one class, whose drawing is split across the part's files by what it draws.
2. `look.cpp`: `draw`, which paints a frame in its order, and `react`, which starts the effects of each frame's events.
3. `paint.h`: the colors, the batch and the brush that every drawing file uses.
4. Then the file for what you're changing, from the list below.

## How a Frame Is Painted

1. The world, as if lit all over: the floor, the rock beyond the wall, the floor's dressing, the remains, the marks on the floor, the soft shadows beneath things, the stalagmites, the crawlers, the caver, the effects flying about and the bats, which fly above it all.
2. The light, a map at half the view's size multiplied over the world: nearly black, with the lamp's warm pool and the stalagmites' shadows cut out of it.
3. What glows, added on top, so that it shows in the dark by itself: the flame, the sparks, the fungus, the eyes, the brass of the lost cavers' lamps, the embers, a bat's tell, with its red eyes and its white ring blinking as it closes, the pick's faint arc and its sweep.
4. The HUD, the banners, the cards and the screens, then the note at the foot and, last, the dev screen.
5. The view, scaled up to the window in whole steps where it can be.

## Its Files

- `look.h` and `look.cpp`: the look, the view and the light's texture, the effects started by each frame's events, and each frame drawn in its order.
- `paint.h` and `paint.cpp`: the look's own colors, the batch of triangles drawn at once, and the brush, which packs the art's pictures into the look's textures as it starts and draws discs, rings, lines, glows, pictures and words from them.
- `world.cpp`: the world beneath the light: `drawFloor`, `drawWall`, `drawDressing`, `drawRemains`, `drawShadows`, `drawStalagmites`, `drawCaver` and `drawPick`.
- `creatures.cpp`: `drawCrawlers` and `drawBats`, the creatures, each Pale Crawler in a tint of its own, and the streak behind a bat's swoop.
- `signs.h` and `signs.cpp`: what the look shows so that the run reads at a glance, as plain numbers a test can check: a bat's tell (`tellOf`), the stretches of the pick's arc (`spansOf`), with whether its one stretch is a whole turn, drawn closed with no sides, the way it's drawn aimed as it turns (`ArcAim`), and each Pale Crawler's tint (`paleTint`).
- `effects.cpp`: the effects, ichor, dust, embers, footprints, stains, flashes, the shake and the motes in the lamplight, and what the look remembers of each creature by its id.
- `light.cpp`: the light map, the stalagmites' shadows, and what glows, with the eyes at the edge of the light, a bat's tell, and the pick's arc (`drawArc`), from the flow's `pickArc`, turned quickly toward each new aim so that it never jumps, and taking a new run's aim at once.
- `screens.cpp`: the red at the view's edges, the HUD, the banners, the title, the cards and the run's end, with the upgrades taken listed by `drawTaken`, as beneath the cards.
- `pause.cpp`: the pause screen, the upgrades taken so far, which the cards show beneath them too, and the note at the foot, such as "Sound off".
- `dev.cpp`: the dev screen's panel, over the dimmed run.
- `words.h`: every word the player reads, with the dev screen's words at the end.
- `fit.h` and `fit.cpp`: where each word goes, and how a line is measured and broken to fit there, with where the caver lies once the view has drifted up at the run's end, below every line of the results.
- `cards.h` and `cards.cpp`: what each card's number is now and will be once the card is taken.

## Working on It

- **The title** shows the game's version, small and dim in its bottom right corner, by `fit::versionLine`, and, where the last session left a crash log, two lines under the best time saying where it is now, by `fit::crashLines`, from `flow.crashTold()`: "Last time the game stopped on an error." and "Its log is %APPDATA%/Wickstand/Wickstand/crash-1.txt". Every line of the title stands inside its narrow centred column, `fit::kTitleWidth`, as wide as its widest line on how to play, and a place too wide for it, as a long `--save-folder` can make, keeps its start and its file's name, with "..." in its middle, so the crash lines are always two, and a letter the font lacks shows as "?"; SDL's log names the place in full. `fit.h` places them all, and a test holds them to their places, both crash lines below the best time and above the caver (decisions 37 and 38).
- **What the device allows** comes from the flow, as `flow.device()` and `flow.soundWaits()`, never from asking which computer it is. Where the sound waits for a first press, the title says "Press any key to hear the cave" in place of how to light the lamp, and where records are handed over as downloads, the dev screen says "Handed to you to download as" above a saved record's name, in place of "Saved beside the game as". The view fits the window's size as it is each frame, whatever that is.
- **Every word lives in `words.h`,** each upgrade's name, its card's sentence and what its number measures among them, so that one test can check them all.
- **Where each word goes is in `fit.h`,** which the look draws with and its test measures with. So a word moved goes to its new place in `fit.h`, not in the drawing, and a new word goes in the lists of `tests/look_fit_tests.cpp`.
- **A card's numbers are worked out in `cards.h`,** from `rules/tuning.h` and the world, with the levels already taken. The look can't use the rules' `statsFor`, since `systems.h` isn't in their front, so a test checks every number a card can show against what `statsFor`, `lampReach` and `raiseUpgrade` make of the same levels (decision 24). A job that changes how an upgrade works in the rules changes `cards.cpp` to match.
- **A number in a card's sentence is the tuning's.** A job that changes one of those numbers in `rules/tuning.h`, as the balance runs will, changes the card's sentence in `words.h` too, and a card given a new number needs it added to `figuresFor` in `tests/look_words_tests.cpp`.
- **The effects move in real time** and wait while the run is held, but the note at the foot answers a key on any screen, so it doesn't.
- **What shows is the flow's, in `flow/shown.h`,** which the bot sees by too, so the two can't disagree: where the view is, before its shake, where the lamp is and how far the light reaches with its flicker's share, how far the eyes shine, when each creature's eyes blink, by the run's own steps rather than real time, how high a bat hangs through its tell and how wide its ring is. The look draws its flicker and its shake by its own clock, but within what `shown.h` says they can be, and the bot is held to the least of them, so a change to the flicker, the shake, the eyes or the ring goes in `shown.h`, and each shake stays within `kMostJolt`, which `look.cpp` checks as it builds (decision 35). The stalagmites' shadows are only drawn: a creature in one inside the light shows dark, but its eyes still shine there, as in the dark, so the bot, held to what shows, sees it by them (decision 36).
- **The run's end** plays its scene first, with the HUD, and the results come when the flow's `resultsUp` says: 3.4 seconds after a fall, 4.5 after a win, or at Enter after the first second. As they come, the view drifts up over a second, by the flow's `resultsFor`, as the prototype's did, so that the caver lies at `fit::kEndCaverY`, below every line, and then their words fade in over 0.4 seconds, by the flow's `wordsFor`, which waits for the drift and for the lamp to go out, so that no line crosses the scene, and the eyes round a fallen caver, which shine no farther than `kEndScene` from it once the lamp is out, stand clear of the words, as `tests/look_fit_tests.cpp` checks (decision 38). The drift is the look's own, on the results only, where the bot presses nothing, so `shown.h`'s view, which the bot sees by, doesn't follow it (decision 36).
- **The arc shows the next swing,** where it will go and where its Backswing will follow, as `docs/DESIGN.md` says, not a Backswing already waiting from the last swing, which `tests/flow_arc_tests.cpp` shows.
- **Still to come:** drips and their ripples, and glowcaps, wait for the rules to have them.
- **A picture of the game can be taken unseen,** until the shots tool comes: play the real flow and look under SDL's offscreen video driver, as the test of the program itself starts the game, and read the window back with `SDL_RenderReadPixels` and `SDL_SavePNG`.

## Its Tests

- `tests/look_words_tests.cpp`: every number written in figures in an upgrade's sentence against the number in `rules/tuning.h` that it describes, as Heavy Pick's 3.6 is `heavyPickDamage`, and every number a card shows, now and once taken, against what the rules make of the same levels.
- `tests/look_signs_tests.cpp`: a bat's tell's colors, its ring's size and its blinking; the stretches of the pick's arc, with Wide Swing and Backswing, a whole turn drawn closed whichever way it's aimed, and its aim turning and starting afresh; and each Pale Crawler's tint, kept for its life and spread across the swarm.
- `tests/look_fit_tests.cpp`: every word the look draws has a letter in the font and fits its place: the banners at twice the size, the title's lines in its column, the crash log's two among them, and the end's lines, each card's name, sentence and number, the upgrades taken in their columns, the HUD's counts and the dev screen's lines; and the run's end stands in order down the view, every line clear of the caver and the eyes round it once the view has drifted.
- The look draws only through SDL, so what it looks like is left to people, from pictures taken unseen and from play. The test of the program itself, in `tests/app_tests.cpp`, draws real frames with SDL's software renderer, so a crash or a failure in the look shows there.
