# Wickdown: The Architecture

This is the map of the game's code: its parts, what each one does, what each may use, where they meet, and how it's all tested. It's built from `docs/DESIGN.md`. The decisions behind it, with their reasons, are in `docs/DECISIONS.md`, and the rules for working on the code, its style included, are in `AGENTS.md`.

It was sized for what the game is: about 11,000 lines, made by one person and a few AI instances. As built, with its comments, the parts and the programs come to about 30,000 lines, and the tests to about 32,000 more, as the table's sizes say.

## The Idea

The rules are a library of plain C++ that knows nothing about SDL, the screen, files or the clock. Everything else uses it: the screens, the bot, the tests and the runner. They all talk to it the same way. They send a **Choice** (play this card at that enemy, take this passage, rest), and they get back **Events**, which say what changed and by how much, and a **View**, which is what the caver can see now.

A run is its seed and its list of Choices, so a replay, a saved game and a bug report are the same small text file, as the design asks.

## The Parts

Each part is a folder in `src/`, with its own namespace and its own CMake library. Every part may use the C++ standard library; the table says what else.

| Part | Namespace | What it does | May use | Size now |
|---|---|---|---|---|
| `rules` | `rules` | A fight and a whole run: the piles, Stamina, the lamp, statuses, damage, effects, moments and perks, enemy patterns, the map, places and their outcomes, silver and rewards. It also makes the View, keeps the record, writes the expedition log's text, and has our own random numbers. Whole numbers only; no clock and no files. | Nothing else | 8,000 lines |
| `content` | `content` | Loads the data files in `data/` into the catalog, checks every entry, and hands over either the catalog or a list of clear problems. No game logic. | The vocabulary and the hash in `rules`; nlohmann/json | 3,600 lines, since each rule in `docs/DATA.md` has its own check and its own words |
| `bot` | `bot` | A small library that picks one of the legal Choices, given a fight's or a run's View and the catalog, by the rules of thumb in `docs/BOT.md`, from Chapter 26. | The Views, Choice and catalog in `rules` | 1,100 lines |
| `words` | `words` | From Chapter 28, the words a player is told that the screens and the runner's show both say, written once, as `docs/WORDS.md` says, and the Field Journal, what the caver has met and seen across runs, as `docs/JOURNAL.md` says. | The Views, Choice, Event and catalog in `rules` | 600 lines, from the show's words |
| `platform` | `platform` | SDL's main callbacks, which run unchanged in the browser; the window, letterboxed at 1280 by 720; mouse and touch as one pointer in game units; files for saves, settings and logs. It's the only part that changes for the browser, and from Chapter 23 `platform::inBrowser()` is the only place in the game that knows it runs in one, as `docs/PLATFORM.md` says. | SDL | 300 lines |
| `sound` | `sound` | Sound effects, each zone's ambience, and the music layers that fall away as the Light drops. Every screen plays through its Sound, `Sound.h`, which names each cue as its file is, in `Cues.h`, and follows the Light with a mood, in `Mood.h`, from Chapter 20. It knows nothing about cards. | `platform`; SDL; SDL3_mixer | 1,400 lines |
| `screen/draw` | `screen::draw` | The drawing layer, inside the screen part: pictures as the platform's assets give them, from Chapter 24, from PNG files on Windows, text (with SDL_ttf and the Roboto Mono font, from Chapter 15), smooth shapes, and the lamplight that dims and closes in at the edges, and from Chapter 28, turning what's drawn, for the fanned hand. Every screen draws through its canvas, `Canvas.h`, in game units. It knows nothing about cards or the rules. | `platform`; SDL; SDL_ttf | 1,700 lines |
| `screen` | `screen` | The title, map, card table, reward, camp, trader, cache, discovery, the run's end, settings and the dev screen. Each one shows the View, animates the Events, and turns clicks and taps into Choices. Nothing depends on hovering, because a phone can't hover; a long press shows what hovering would. | The fronts, Choice, Event, View and catalog in `rules`; from Chapter 28 `words`; `screen/draw`; `sound`; `platform`; SDL | 10,900 lines, with the card table's 4,500 and the run's screens' 2,700 |

The three programs:

| Program | What it does | May use |
|---|---|---|
| `game` | The game itself, `Wickdown.exe`, which wires the parts together: it loads the catalog, starts each fight, makes the Choices its screens ask for and saves, and its screens draw on the real canvas. Still to come: started with `--replay <record> --shots <folder>`, it will play a record back in a hidden window and save a picture after each Choice, plus a file of timings. | Every part |
| `tests` | The doctest tests, the contracts among them. Tests may read the whole state, not just the View, and from Chapter 15 a screen's test hands it the recording canvas, which records what it drew, and from Chapter 20 the recording sound, which keeps what it was asked to play. They play the real sound into memory, with no speakers. | `rules`, `content`, `bot`, from Chapter 28 `words`; the screens; the canvas in `screen/draw`; the sound's shared headers; doctest |
| `canvas_tests` | From Chapter 15, the real canvas's harness: the contract's checks of measuring and wrapping, run on the real canvas, and what it draws, read back from a surface, with no window. | `screen/draw`; SDL; the contract's checks of a canvas's text; doctest |
| `runner` | Replays records without a window, and from Chapters 26 and 27 runs the bot, and balance batches of thousands of seeded runs. | `rules`, `content`, `bot`, from Chapter 28 `words` |

The game and the runner add about 2,700 lines, so the code comes to about 30,000 lines, plus the data files and about 32,000 lines of tests.

### What the Table Means

- Each part uses only parts above it in the table, so there are no loops.
- Nothing in `rules`, `content` or `bot` can see SDL. So `tests` and `runner` are console programs that finish in seconds, and the same code builds for the browser untouched.
- `rules` never uses `content`. A program loads the catalog with `content` and hands it to the rules when a run starts, so tests can hand the rules a catalog of made-up cards instead.
- The screen and the bot may read the catalog. A card's name, cost and text are printed on it, so they're no secret: the View carries ids, and anything printed on a card or known about an enemy comes from the catalog. What's off limits is the fight beyond its View.
- A missing picture draws a labeled box, and a missing sound stays silent, so content can arrive before the art does.
- A screen draws only through the canvas in `screen/draw`, never with SDL itself, so a test can hand it the recording canvas instead of the real one and check what it drew without a window. The canvas holds nothing from the rules or SDL, so the tests may include it, and nothing else of `screen/draw`.

These rules are enforced, not just hoped for:

- `rules` isn't linked to SDL, so an SDL include there won't compile.
- A test reads every `#include` in `src/` and fails on one the table doesn't allow, such as the bot reaching past the View. It's a CMake script, so it needs nothing more installed.
- From Chapter 15, another reads every screen, the game program and the sound, and fails on one that draws with SDL itself, rather than through the canvas.

## Where the Parts Meet

These shared headers, in `src/rules/`, from Chapter 15 the canvas, in `src/screen/draw/`, from Chapter 20 the sound's, in `src/sound/`, from Chapter 21 the list of pictures, in `src/screen/`, and from Chapter 23 the device, in `src/screen/`, and where the game runs, in `src/platform/`, with from Chapter 24 the assets, and from Chapter 28 the words part's, in `src/words/`, with from Chapter 30 the game's version, in `src/game/`, the pace, in `src/screen/`, the settings and the expedition log, in `src/screen/run/`, and the saves and the crash log, in `src/platform/`, are the only code that two parts share, so they change only with the owner's OK:

- **The vocabulary:** the design's statuses, its fixed lists of effects, conditions, moments, perks and outcomes, the parts a number is made of, and the shape of a card, an enemy, a find and a discovery, and of the catalog that holds them all. The data files are written in it, `content` reads it, and `rules` carries it out. The data files' format mirrors it, so a change to that format is a change here too. A card that needs a new kind of effect means a change here, not a clever entry in a data file.
- **The fronts of a fight and a run:** each one lists the legal Choices, from Chapter 26 with `allowed()`, applies a Choice and returns its Events, and gives the View and the record. The screens, the bot's callers and the runner all go through them. Only the tests may read further. From Chapter 31, why a fight's take-back is refused, `rules::TakeBackRefusal`, is in `TakeBack.h`, which `Fight.h` includes, so `Fight.h` keeps to 500 lines as Chapter 31's supplies join it.
- **Choice:** everything a player can do, each one a short line of text, such as `play 3 0`, `end`, `path 1` or `camp rest`. The dev screen's commands are Choices too, so a bug found there comes with its replay.
- **Event:** what changed, and by how much: the Pale Crawler lost 5 health, your Guard went down by 4, the Light dropped by 1, a card went from the hand to the discard pile, a find took effect. Events are small, and they're enough to animate. A hit and a gain of Guard also carry the parts their number is made of, worked out once by the rules, and who and what it came from, so every number explains itself and no screen redoes the rules' sums. They never carry what the View leaves out, so intentions reach the screen only through the View.
- **View:** from Chapter 26, a fight's in `View.h` and a run's in `RunView.h`, which the bot may read, since no front is its to include: what the caver can see: health, Guard, statuses, Stamina, Light, the hand, what's in each pile (never the draw pile's order), the enemies and their intentions as far as the lamp allows (the kind of move, which move it is, and its number, with the parts it's made of, and for an attack, how many times that hit lands; the kind only; or nothing), and the map as far as the lamplight reaches. Cards, enemies and finds appear in it as ids, and what's printed on them or known about them comes from the catalog. What the lamp hides isn't in the View at all, so no screen can show it by mistake, and the bot can't read it.
- **The record:** the rules version, the seed, how the run began (a normal start, or a setup from the dev screen or a test), and the Choices. The rules version has two parts: a number we raise when the engine changes, and a fingerprint taken from the numbers in the data files, so a save made before a card was retuned says so.
- **The hash:** the FNV-1a hash in `Hash.h`. A fight's hash proves a replay reached the same end, and `content` takes the data's fingerprint with it, so both are made the same way on every computer.
- **The canvas:** `Canvas.h`, in `src/screen/draw/`, the drawing layer that every screen draws through, in whole game units, 1280 by 720 whatever the window's size. It fills and outlines boxes, draws lines, draws a line of text in a box, sized and aligned, and a line of spans, each a piece of text with its own color and weight; it gives a line's width and height, and wraps text and spans to a width, by rules it states; it draws a picture by name into a box, from Chapter 21 at the picture's own shape, fitted inside the box and never stretched, as `fittedBox()` says, and a missing one as the whole box, labeled with its name; it lights the whole screen by the lamp's Light; and from Chapter 28, it turns everything drawn between `turn()` and `unturn()` about a point, as the fanned hand's cards are turned, but never the lamplight; and from Chapter 29, as the card table's restored look needs, it draws a picture tinted by a color, so a figure darkens with the Light, reddens when it's hit and fades as it falls, a box filled and edged with its corners rounded, and a glow, a soft round shape that fades to nothing at its edge, which from the look survey's seams may add its light to what's under it, so it never darkens it, as an ember's and a spark's do. The game hands a screen the real canvas, which draws with SDL and SDL_ttf, and a test hands it the recording canvas in `tests/contracts/RecordingCanvas.h`, which records what it drew. It holds nothing from the rules or SDL, so the tests may include it.
- **The pictures:** from Chapter 21, `Pictures.h`, in `src/screen/`: every picture the game draws, named as its file is in `assets/pictures`, as the Canvas names it, with its size in pixels and whether it has a background, as the art orders in the book's evidence define them: the caver, the title's, the four caves, a picture for each card that isn't a mended form, and one for each enemy. It says which picture a card shows, a mended card its card's, an enemy shows, and which cave is behind a fight. It holds nothing from SDL, and only names the rules' catalog and zones, so the tests, and the real canvas's harness, may include it.
- **The sound:** from Chapter 20, `Sound.h`, `Cues.h`, `Mood.h` and `MixerSound.h`, in `src/sound/`. A Sound is what every screen plays through: it plays a cue once, and sets the mood, which plays beneath everything. `Cues.h` names each of the game's sounds as its file is, with what plays it, and `Mood.h` says how each place's music, its ambience and the lamp's hiss follow the Light. The game hands a screen the real sound, `MixerSound`, which plays through SDL3_mixer, and a test hands it the recording sound in `tests/contracts/RecordingSound.h`, or plays the real one into memory. A Sound answers nothing, so it can never change a game. None of them holds anything from the rules or SDL, so the tests may include them.
- **The device:** from Chapter 23, `Device.h`, in `src/screen/`: a `screen::Device`, which is all a screen learns of where the game runs, with its four fields, `canQuit`, `fullScreenKey`, `soundWaitsForClick` and `uprightNote`, as Windows has them unless a browser changes them; `screen::Pointed`, which every screen is, with `leave()` for the pointer leaving; and the note to turn a phone held upright. It holds nothing from SDL, so the tests may include it, and hand a screen either device.
- **The bot:** from Chapter 26, `Bot.h`, in `src/bot/`: `bot::chooseInFight()` and `bot::chooseInRun()`, which pick one of the legal Choices from a View and the catalog, the names of the bot's ten rules, and `bot::Leanings`, as `docs/BOT.md` says, which the runner's batches and the tests call.
- **The words and the Field Journal:** from Chapter 28, `Words.h` and `Journal.h`, in `src/words/`: the words a player is told that the screens and the runner's show both say, from a View, an event and the catalog alone, as `docs/WORDS.md` says, and `words::Journal`, what the caver has met and seen of each enemy, kept in the settings' save, as `docs/JOURNAL.md` says. Neither holds anything from a front or SDL, so the screens, the runner, the game and the tests may include them, and the bot may not. From Chapter 28 too, a LightChanged event carries its by and id, as `Event.h` says, and `rules::STAMINA_PER_TURN` is in `View.h`.
- **Where it runs:** from Chapter 23, `Browser.h`, in `src/platform/`: `platform::inBrowser()`, the only place in the game that knows it runs in a browser, which only the platform and the game may include, as `docs/PLATFORM.md` says.
- **Shipping:** from Chapter 30, as `docs/SHIP.md` says: `Version.h`, in `src/game/`, the game's version, `game::VERSION`, which the screens, the runner and the tests may include, and nothing else of the game; `Pace.h`, in `src/screen/`, the card table's pace; `Settings.h` and `Expeditions.h`, in `src/screen/run/`, the settings and the expedition log, as the run's screens show them and the game's saves keep them; and `Saves.h` and `Crash.h`, in `src/platform/`, the saves, written off the game's thread on Windows, and the crash log. The words part's `Words.h` gains the card table's help.
- **The assets:** from Chapter 24, `Assets.h`, in `src/platform/`: the one way the drawing layer and the sound reach the pictures, sounds and music, by their paths in the assets folder: whether one is ready, `platform::assetReady()`, asking for one, `platform::wantAsset()`, and a picture decoded, `platform::loadPicture()`. On Windows every asset is ready, and in a browser each is once it has arrived, a picture coming from the smaller copy the browser decoded, as "The Assets" in `docs/WEB.md` says. It holds nothing from SDL but its surface's name, so the tests may include it, and the screens may not.

## One Choice, From Click to Screen

1. The card table turns "Pick Swing, then the Pale Crawler" into the Choice `play 3 0`.
2. The run checks that it's legal and resolves all of it at once: the hit, Guard, any deaths, any finds or Gear that take effect, and perhaps the end of the fight. It adds the Choice to the record and returns the Events.
3. The screen plays the Events back at its own pace. The card flies, the Crawler flinches, its health falls by 5, the number floats up and the pick's sound plays.
4. When the Events are done, the screen reads the View and waits for the next click.

The bot's callers do steps 1 and 2 and skip step 3. The game saves after every Choice, and loading replays the record without animation, which takes a moment.

In Debug builds, the screen checks that its numbers after playback match the View. A difference means an Event is missing.

The rules always know where you are: in a fight, choosing a card, at a camp. The screen only shows it, so which screen to show comes from the View.

## Keeping Replays Exact

- Whole numbers only in the rules, as the design says.
- Our own small random number generator and shuffle, about 40 lines. The standard library's shuffle and number distributions give different results in Visual C++ and in the browser, which would break replays.
- One stream for each of the design's five (the map, rewards, shuffles, fights and discoveries), each made from the run's seed and the place where it's used, so nothing done in one place changes the dice anywhere else.
- No unordered containers or unstable sorts in the rules, because their order differs between compilers too.
- Nothing in the rules reads the clock, a file, or anything else outside them.
- From Chapter 25, the same-order check holds the parts that decide a game to this on every build, and the same records replay to the same hashes on Windows and in Node, as `docs/SAME.md` says.

## The Data Files

The data files are JSON, in `data/`, and `content` loads them into the catalog with nlohmann/json, which arrives in Chapter 8. Their format, file by file and field by field, with every rule `content` checks and the exact words of each problem, is in `docs/DATA.md`.

- `cards.json`, `enemies.json`, `finds.json` and `discoveries.json` hold the game's content, written in the vocabulary.
- `tuning.json` is the one tuning table, for every number the design doesn't give: the caver's starting health (50), silver after a fight, prices, rarity odds, the hand limit and the most enemies a fight can hold.
- Cards keep their own text in the files, and a check makes sure the numbers in each card's text match its effects.
- When an entry breaks a rule, `content` names the file, the entry and what's wrong, and the program stops and shows that list. A mistake in a data file fails a clear check; it never breaks the build.
- The runner can load another data folder, so balance batches can try new numbers without a rebuild.

## How It's Tested

| Test | What it checks | When |
|---|---|---|
| Compiler and layering | `/W4` with no warnings, and from Chapter 25 every warning Clang gives by default in the web's build, -Wswitch among them, so every switch on an enum names its cases; and the include check | Every build |
| Standing orders | The length check, the test file check, the whole numbers check, the drawing check and, from Chapter 22's review, the views and saves check: no line of code over 80 characters and no file of code over 500 lines, from Chapter 30's seams the project's own scripts among the code, its PowerShell, its JavaScript and its CMake files, wherever they are but `third_party/` and `out/`, every test file built into its program, no `float` or `double` in the rules, nothing but the drawing layer drawing with SDL, and no screen or the game reading past a View, or reading or writing a file but through the platform, and from Chapter 24 nothing but the platform reading a picture, and from Chapter 25 the same-order check: nothing in the rules, the content, the runner or the bot that two standard libraries may order differently, such as an unordered container, `std::shuffle` or `std::sort`, and from Part 5's review no runner reading past a View either | Every build |
| The real canvas | Its own harness: the canvas the game draws with measures and wraps by `Canvas.h`'s rules, as the contract's own checks say, measures as the recording canvas does, from Chapter 25 on Windows and in Node alike, and draws what each call says, read back from a surface, from Chapter 28 turned between `turn()` and `unturn()`, a turned box's and picture's edges smooth, and from Chapter 29 a picture tinted, a rounded box and a glow, from the look survey's seams one that adds its light too, and how smoothly they're drawn | Every build |
| The same game | From Chapter 25, as `docs/SAME.md` says: CTest runs the three test programs in Node in the web preset, with the same cases as on Windows, none marked for one build, and the runner check with the runner in Node; and the no-decoder check holds the page's code to having no reader of a picture's file | Every build |
| Contracts | The design's rules as doctest tests, written before the code in Chapters 5, 6, 7, 8, 11, 12, 14, 15, 16, 20, 21, 23, 24, 25, 26, 27, 28, 29 and 30, and from Chapter 22 the docs check's own tests, and from Chapter 24 the measuring script's own cases, and from Chapter 25 the same-order and no-decoder checks' own cases. They're the owner's, and no one edits one to make it pass. The contract check holds them, the shared headers, the canvas among them, `docs/DATA.md`, `docs/DOCS.md`, from Chapter 23 `docs/PLATFORM.md`, from Chapter 24 `docs/WEB.md`, from Chapter 25 `docs/SAME.md`, from Chapter 26 `docs/BOT.md`, from Chapter 27 `docs/BALANCE.md`, from Chapter 28 `docs/JOURNAL.md` and `docs/WORDS.md`, and the real canvas's harness's test of every picture's pixels, and from Chapter 29 its tests of the canvas's tinted pictures, rounded boxes and glows, and from Chapter 30 `docs/SHIP.md`, to their hashes in `tests/contracts.sha256`, so a change to any of them shows in the diff. | Every build |
| Engine tests | Each piece of the rules, with made-up cards, so Chapter 27's tuning can't break them. They may read the whole state. | Every build |
| Content checks | Every data file loads, every entry is valid, the numbers in each card's text match its effects, the starting deck is exactly the design's, and the map rules hold on 1,000 seeds. | Every build |
| Golden replays | A few recorded runs must end exactly as before: for now, a fight against each foe, a run, and from Chapter 25 a run saved in a browser, which the runner check replays to its hash in every preset, Windows' and the web's in Node. When one changes on purpose, we raise the rules version and record it again. From Chapter 26, the golden batch, `tests/batches/seeds-1-10.txt`, the first ten seeds as the bot plays them, which every preset's batch must match, made again when the bot or the rules change on purpose. | Every build |
| Memory | The tests and checks again, built with AddressSanitizer, which stops a program at its first bad use of memory | Before a job is done |
| Soak | Hundreds of seeded runs of random legal Choices (later, the bot's), checking after each Choice that the Light stays from 0 to 10, no card is lost or copied, a View in the Dark holds no intentions, every run ends, and saving then loading gives the same state. Chapter 16's lists no packing among its Choices, so from Chapter 31 `tests/engine/SupplySoakTests.cpp` is its twin with packing: its 60 runs pack and play supplies, keeping them in every other fight, and the pack is checked after every Choice, each fight's hand as it starts and what each fight leaves of the pack, by its supplies' numbers. | Every build; 10,000 runs with the runner |
| The art | From Chapter 21: every card and enemy in the data has its picture in `Pictures.h`, and every picture there its file, at its size and with or without its background, read pixel by pixel in the real canvas's harness; a picture keeps its shape in any box; and the picture check, `CheckPictures.cmake`, holds every file in `assets/pictures` to the art orders' names and sizes, whatever the list says | Every build |
| Pictures | Still to come: `game --replay <record> --shots <folder>` will make the same pictures every time, for an AI to look at and for the owner to review. Until then, a throwaway harness in the build folder draws them, as the handover says. | After changes to the screen |
| Balance | The runner's batches, as `docs/BALANCE.md` says: from Chapter 27, `runner numbers` counts a batch's win rate, where runs end, each kind of fight's turns, health and Light at its end, the places, the silver, and each card's and find's offers, picks and runs, and `runner compare` judges a change over the same seeds, against the owner's targets | Chapters 26 and 27 |
| The long job | From Part 5's review, its own tests, `tests/LongJobTests.ps1`: a few of `tools/longjob.ps1`'s batches over three seeds, with that build's runner, into which they plant a batch under another's name, one unfinished or missing, a changed runner or find's data, a runner left going by a stopped job, a loss moved between levels, a target turned, a never batch that took its card and a comparison's raised counts, each of which the job must name, set aside or refuse; and a trial too short to judge settles no target | Every build, on Windows |
| Crashes and the release | From Part 6's review, as `docs/SHIP.md` says: CTest's crash check, `tests/CheckCrash.cmake`, crashes copies of the windows-debug game in child processes, by its error, a real fault, an error it didn't raise and in a practice fight, and sees each end with its log, named only by fixed words, replayed by `runner crash`, and renamed unchanged at the next start; and the release's notices, `tools/release-notices-tests.ps1`, held to their inventory, which must fail when one is taken away or emptied. Both in the Windows presets, the crash check in windows-debug alone, from `tests/WindowsChecks.cmake` | Every build |
| Playing | The owner, with the dev screen to set up any fight quickly. | Always |

The tests are two console programs, ours and the book's own as a second check, run by CTest along with the real canvas's harness and the checks, each a CMake script in `tests/`. The tests take about a minute and a half in the Debug build, seconds in the Release build, six to nine minutes in the AddressSanitizer build, nearly all of it `tests.exe`, which plays the real sound into memory, and about half a minute in Node, where the web's Release build runs them. From Part 5's review, the long job's tests add about half a minute in the Debug and Release builds, and about a minute in the AddressSanitizer build. One command, `check.ps1`, builds every preset, Debug, Release and AddressSanitizer, and runs every test and check in each, stopping at the first failure, so a failed build can't pass for a good one. Every AI instance runs it before it says a job is done, as `AGENTS.md` says.

### Testing a Screen

A screen's test hands the screen the recording canvas, `RecordingCanvas` in `tests/contracts/RecordingCanvas.h`, which draws nothing and records each call as it was made, with its place in the order, so the test can check what was drawn where without a window. Its helpers find the calls of a kind, with a text or of a picture, over a point or inside an area, and the text drawn inside one. It measures by its own rules, which stand in for Roboto Mono's: every character is 3/5 of its font's size wide, in either weight, and a line 4/3 of it tall, rounded down, so a Small character is 12 units wide and a Small line 26 tall. It has only the pictures it's given, so in most tests every picture is missing. From Chapter 28, it turns nothing, but each call records the turns it was drawn in, so a test sees a card drawn turned. The checks `checkMeasuring()`, `checkWrapping()` and `checkSpanWrapping()`, in `tests/contracts/TextCheck.h`, hold any canvas's measuring and wrapping to the rules in `Canvas.h` that hold whatever its font, measuring only with that canvas's own widths, so they check the real canvas too, in its own harness, `canvas_tests.exe`, whose files are in `tests/canvas`. It opens Roboto Mono with no window, and draws on a surface with SDL's software renderer, so it reads back what each call drew, the lamplight at every Light among them. A screen's test that listens hands it the recording sound, `RecordingSound` in `tests/contracts/RecordingSound.h`, and the tests play the real sound into memory, with no audio device, and check what it played.

### The Book's Tests

The book's tests are in `tests/book`, copied from the book's repository and changed only where our contract names things differently or chose another convention. A few check a rule of the book's where ours kept its own, so CTest passes while each fails exactly as expected, and reports any that fails more or less often:

- Of Chapter 7's, "The View hides the draw pile's order" is marked `expected_failures(1)`: it expects the View's draw pile sorted by card id, and ours sorts it by number.
- Of Chapter 11's, "An enemy's statuses go to the hero, and its triggers' to itself" is marked `skip()`, as not comparable: it checks where an effect goes when the data leaves its target out, and our format always names it.
- Of Chapter 12's, two found rules that ours then took from the first build, as `docs/DECISIONS.md` records, and both pass: "Half an odd health rounds down, as every half does" and "A chance needs two picks, each a move with a weight of 1 to 99". Three are marked `expected_failures(1)`. "Below half means below it, and the pattern waits for a rule" expects the pattern to wait while a rule's move is made, and in ours that move takes its turn in the pattern, which then goes on. "The last enemy's death ends the fight before anything answers" expects nothing to answer the last enemy's death, and ours wakes what answers it, as it does for every death. "Only an enemy can call enemies in, and only ones the data has" expects a card that calls an enemy in to be refused, and ours lets a card call enemies in.
- Of Chapter 12's tests of taking a card back, in `Chapter12UndoTests.cpp`, copied once ours could, in Chapter 16, all eight pass. Ours says why a choice can't be taken back with `takeBackRefusal()`, so the copies check its reason where the book's check what `canTakeBack()` gives, and two reasons have other names: the book's DrewACard is our `DrewCard`, and its UsedChance our `UsedRandomNumber`.
- Chapter 14's, in `Chapter14Tests.cpp`, all pass, "A dev command can be taken back, since it shows nothing new" among them.

The book's Chapter 16 tests, of the map, the run, its places and its data, in `Chapter16MapTests.cpp`, `Chapter16RunTests.cpp`, `Chapter16PlaceTests.cpp` and `Chapter16DataTests.cpp`, were copied from the book's Chapter 19 folder, with its change to taking back in a run. The book's front of a run differs from ours more than its fight's does, so `tests/book/TestHelpers.h` has helpers that put it into our words, and says how: what the hero brings is our setup's, where the book's is its tuning's; our Path names a column on the next level, where the book's names a place in the map's list; our map always has a place on every level, so the book's short test map, `line()`, is the last levels above the boss, and the hero starts just above it; our trader marks what's sold, and our finds keep a broken one, marked broken. Our `runTuning()` holds the book's own numbers wherever the design leaves a number to the tuning, such as the trader's prices and the starting silver, so a test of what the tuning says asks with the tuning it was written for. The data's JSON is in our format, with each option's numbers in its text, and every zone's encounters after a test's own, which our loader needs and the book's doesn't, so each is refused, or not, for what its check is about.

Of the 45, 39 pass. In "The run's tuning refuses odds that aren't out of 100, and more", two of the seven fields, the book's commonOdds and fightSilverLeast, have none of ours, so our loader refuses them as fields tuning.json doesn't have, not for the book's reasons. Three are marked `skip()`, as not comparable:

- "A run allows no take-backs, though its fight on its own would": our Run has no `canTakeBack()` or `takeBack()`, and its fight refuses every take-back itself, from its start.
- "A run needs a fight and a hard fight in each zone, and a boss": our rules have no check of a whole catalog. `checkRunSetup()` checks the encounters one setup's map names, and the loader checks that `encounters.json` has them all.
- "A discovery's choice of a card waits for the caver to make it": ours takes the card with the option, in one choice, so no phase waits for it.

Three of the book's rules were better than ours, and ours took them after the second check, so their tests pass: a camp refuses a trim at 10, so its one choice is never wasted; a cache gives 50 silver once the hero has every find; and arriving at a place wakes the finds' `place_entered` triggers, so the book's Warm Stone heals.

Three are marked `expected_failures()`, since each checks a rule of the book's where ours has its own:

- "The map shows each place's kind only as far as the light reaches" expects the boss's kind hidden below the lamplight, and ours always shows it. It fails once.
- "A discovery needs two or three options that the format knows" expects an option whose `pick_card` comes before another outcome to be refused, and ours allows it. It fails once.
- "The run's tuning loads, and what it leaves out keeps the design's" expects the book's numbers for the rare cards' odds, 3, and the camps' weight, 13, and ours are 10 and 12. It fails twice.

The book's Chapter 20 tests, of the sound part's promises, in `Chapter20SoundTests.cpp`, were copied with them, from the book's Chapter 20 folder. Our sound says which layers play and whether the lamp flickers, where the book's gives each a volume and a gap, so `tests/book/SoundHelpers.h` makes the book's functions from our `moodAt()`, and says how. Of the 5, 3 pass, and two are marked `expected_failures()`:

- "In the Dark only the base plays, and more quietly than in the Dim" expects the base quieter in the Dark, and ours plays every layer at its own level. It fails once.
- "The lamp hisses while it's lit, and flickers only in the Dim" expects the lamp to flicker more often as the Light falls, and ours waits as long at every Light in the Dim. It fails twice, at 2 and 3 Light.

The book's Chapter 23 tests, of the screens' side of the platform layer, in `Chapter23Tests.cpp`, were copied from the book's Chapter 23 folder. The book's screens each hold what they show and are told of the time, where ours are told what they show in each call, and our title asks the game for what a click or a key means, where the book's does it, so `tests/book/ScreenHelpers.h` makes the book's title and card table from ours, `TitleFront` and `TableFront`, and says how. Our tip of the Pale Crawler's next move names the move, so the copy looks for "The Pale Crawler's Bite will", where the book's looks for when the move comes, and our card table explains what's pointed at at once, so the book's wait for pointing is 0 here. Of the 7, 4 pass: pointing, a tap and a long press on the table, and Escape where the game can't quit, though our title has no Quit on any device. Three are marked `expected_failures()`:

- "On Windows, the title is as it was" expects a Quit button on Windows, and our title has none, since Escape quits, as it always did. It fails once.
- "Where there's no full-screen key, a button on the title switches full screen" expects the game to start filling the screen, and ours starts in its window, as a page in a browser must. It fails once, at a `REQUIRE`, which ends it. Started filling the screen, it passes the rest, so our button switches full screen at each click.
- "Where sound waits for a click, the title waits in the Dark for the first click or key, which does nothing more" expects the title to tell its sound it's in the Dark, at 0, as it opens, and ours tells its sound nothing before the first click or key, after which the game starts the sound and sets the title's mood. It fails twice, once in each of its subcases.

The book's Chapter 24 test, of what its browser build showed the screens must do, in `Chapter24Tests.cpp`, was copied from the book's Chapter 24 folder. It asks the title as Chapter 23's do, with the same changes: `TitleFront`, given no Art, for the book's `TitleScreen`, `Key` for its `screen::Key`, the helper `shows()` for its `RecordingCanvas::shows()`, and a point in whole game units. From Chapter 25, ours keeps its rule, as `docs/SAME.md` says, so its one test is no longer marked, and passes. Until then, it was marked `expected_failures()`:

- "Where sound waits for a click, Escape isn't the first key, since a browser plays nothing for it" expects the title to stay in the Dark at Escape, and ours lights at it, as the first key, Escape among them, as `docs/PLATFORM.md` says. It fails twice: the title is lit, and doesn't say to light the lamp. The click after it, where our title has no button, does nothing, and the title stays lit, as its last check asks. In a browser, ours lit a title whose sound couldn't start until the next click or key, which entry 7 in `docs/WEB-CHANGES.md` put to the owner, who chose the book's rule.

The book's Chapter 25 test, of the same game on every build, in `Chapter25Tests.cpp`, was copied from the book's Chapter 25 folder. That folder holds no check of its own: the book's WEB.md names one, `same_order`, as ours is named, which finds the unordered containers and the library's shuffles and distributions in the rules and the content, and ours finds all of those, and more, as `docs/SAME.md` says, in the runner and the bot too. The test asks the dev screen, which ours shows a fight on its own, so `tests/book/ScreenHelpers.h` makes the book's dev screen from ours, `DevFront`, with our `Fight` for the book's `LoneFight` and its `FightInPlay`, and says how. Ours names a card's target, `NO_TARGET` for none, and writes a hash as 16 hexadecimal digits, in lower case, as `hexHash()` does, where the book's test writes it in decimal. Ours is told of a click only as SDL's events, which no test may make, so `DevFront` can't pass a click on: it fails a test that clicks on any text ours drew, which every button of ours has across it, and does nothing anywhere else, as ours does there. Its one test is marked `expected_failures()`:

- "The dev screen shows the fight's hash, and its Replay plays the record again from the seed to the same hash" expects the dev screen to show the fight's hash, and a Replay that plays the record again and says it came to the same hash, as the book's WEB.md asks, so a browser's replays can be checked by hand. Ours has neither, since `docs/SAME.md` proves a browser's replays another way, on every build: the game says the run's hash in its log each time it saves the run, and a run saved in a browser is a golden record, which the runner check replays to that hash in every preset. Nothing in our documents asks the dev screen for a hash or a Replay, or rules them out. It fails three times: no hash is shown, nothing says Replay, so the click lands in the top left corner, where ours has no button, and nothing says it replayed.

The book's Chapter 26 tests, of the bot, in `Chapter26Tests.cpp`, were copied from the book's Chapter 26 folder. The book lists the legal Choices with `rules::legalChoices()`, in a header of the rules' own, and ours with the fronts' `allowed()`, which list the same Choices in an order of their own: in a fight, ending the turn first, where the book's lists it last, and between fights what takes nothing or changes least first, where the book's goes by the order of its kinds. So the copies ask `allowed()`, and their player who always takes the first legal Choice is ours, who ends every turn, since `docs/BOT.md` lists ending the turn first, and so loses the first fight. A run on its seed's own map is our `newRun()`, with the data's tuning, its starting deck and health, which the book's tuning holds, and its fingerprint; our View says the level the hero is on, where the book's says the place; and our run ends Won or Lost, where the book's ends Over. Both pass: the bot picks only from its list, gives the same Choice for the same View, and the one Choice when it's given one; and over seeds 1 to 20 its runs reached level 232 in all, where Choices by chance reached 138 and always the first 20. In a throwaway harness, the book's player of the first Choice, given the book's order, reached 211, so the bot goes deeper than it too.

The book's Chapter 26 folder has a check too, its include check, `CheckIncludes.cmake`, which CTest runs, so it isn't copied. Its one change is that the View's kind gains `View.h`, so its bot may read the Views, Choice and the vocabulary, and nothing else of the rules, as ours may, and neither may include a front or the content. Ours has the run's View in a header of its own, `RunView.h`, of the View's kind, where the book's has it in `View.h`, so the book's check, run on our tree, refuses our bot's `rules/RunView.h` as one of the rules' own headers. The twelve other problems it finds there are older, what our table allows and the book's doesn't: the rules' hash for the content, Emscripten's headers for the platform's browser side, and SDL and the platform's headers for the tests.

CTest passes while each of the book's tests marked this way fails just as many times as it's marked, and reports any that fails more or less often.

## Folders

```
data/              the JSON data files
docs/              DESIGN.md, ARCHITECTURE.md, DECISIONS.md, DATA.md,
                   DOCS.md, PLATFORM.md, WEB.md, WEB-CHANGES.md, SAME.md,
                   MAP.md and HANDOFF.md; each part's README.md is in its own
                   folder
src/rules/         rules
src/content/       content
src/bot/           bot, from Chapter 26
src/words/         words, the words both the screens and the show say, and
                   the Field Journal, from Chapter 28
src/platform/      platform
src/sound/         sound
src/screen/        screen, with what every screen shares
src/screen/draw/   screen::draw, the drawing layer
src/screen/debug/  screen::debug, the practice fights' screens, and the
                   fight's log and the dev screen over every fight
src/screen/run/    screen::run, the run's screens
src/screen/table/  screen::table, the card table
src/game/          the game program
src/runner/        the runner program
tests/             the tests program, with the contracts in tests/contracts/
                   and the screens' tests in tests/screen/, its run/ and
                   table/ apart; the book's tests in tests/book/; the
                   real canvas's harness in tests/canvas/; the golden
                   records in tests/records/, and from Chapter 26 the
                   golden batch in tests/batches/
assets/            pictures, in assets/pictures/, sounds, in assets/sounds/,
                   and music, in assets/music/, and from Chapter 24 the
                   pictures' smaller copies for the browser, in
                   assets/web/pictures/
third_party/       SDL3 and doctest, then nlohmann/json, SDL_ttf with
                   the Roboto Mono font, and SDL3_mixer's source
```

## How It Arrives

It follows the order in `docs/DESIGN.md`, and every chapter has something to play:

- **Chapter 5:** the skeleton: the `game` program, named `Wickdown.exe`; `platform`, with SDL's main callbacks and the window; and `tests`, with the chapter's contract.
- **Chapters 6 and 7:** `rules`, with the first cards and the Pale Crawler written in code.
- **Chapter 8:** the data files and `content`, which take those over, and the Drip Bats.
- **Chapter 11:** statuses, Gear, the first finds and their perks.
- **Chapter 14:** the screen part, starting with `screen/draw` and the dev screen.
- **Chapter 15:** the drawing layer's canvas, which every screen draws through, with SDL_ttf and the Roboto Mono font.
- **Chapter 16:** the run, the record and saving.
- **Chapter 17:** the card table and the lamplight.
- **Chapter 18:** the full data files.
- **Chapter 19:** the run's screens and the card table, merged into one game.
- **Chapters 20 and 21:** `sound`, then the pictures.
- **Chapter 22:** the documents: each part's README, the map of the code and the handover, kept true by the docs check.
- **Chapter 23:** what the browser changes, in `docs/PLATFORM.md`, with the device every screen learns it from.
- **Chapter 24:** the browser's build, with Emscripten, as `docs/WEB.md` says: the `web` preset, the page, the title within 15 MB, measured, the pictures' smaller copies, the saves in the page's storage, and the tests and the runner in Node.
- **Chapter 25:** the same game on Windows and in a browser, as `docs/SAME.md` says: every test in Node, the same records, the same-order check, bad data reported with nothing thrown, and the web's last two needs.
- **Chapters 26 and 27:** `bot` and the runner's balance batches.
- **Chapter 28:** the Field Journal, the words part, with what a player is told of the Light and a camp's mend, and the bot's three changed rules, by three builders at once, each in a copy of its own, merged, and then made whole where their work met.
- **Chapter 29:** the card table's look, restored from the first build's, by a survey and its jobs.
- **Chapter 30:** settings, the expedition log and shipping, as `docs/SHIP.md` says, by two builders at once, the player's side and the shipping side, merged, and then made whole where their work met, with the release made and checked by `tools/release.ps1`.

Until the screen part arrives in Chapter 14, the game program shows each fight in SDL's own debug text. From Chapter 15, those debug screens are in the screen part, and draw on the real canvas, and from Chapter 16 the run's screens and the card table took their places, merged into one game in Chapter 19. What's left of them is the practice fights' choice, the fight's door to the card table, its log, the dev screen and the list of the data's problems.

## Working in Parallel

The parts let a few AI instances work at once without touching the same files: one on `rules`, one writing the data files (Chapter 18's content instance), one on `screen` and `sound`, and one on `bot` and the runner. Each part's tests check its own work, and the shared headers are where the owner keeps control. Instances that draw share one drawing layer, the canvas, which is frozen as a shared header before they start, rather than each writing its own. Two that work on screens at once each have a folder of the screen part, the run's screens in `src/screen/run` and the card table in `src/screen/table`, with a namespace of its own, a list of its own files and a folder of its own for its tests. Files stay under 500 lines, so an instance can read a whole file before it changes one.

## Left Out on Purpose

An entity-component system, a scripting language, an event bus, plugins, threads of our own but the one that writes the saves on Windows, from Chapter 30, and a layout engine. At 11,000 lines with one fixed layout, each would cost more than it saves.
