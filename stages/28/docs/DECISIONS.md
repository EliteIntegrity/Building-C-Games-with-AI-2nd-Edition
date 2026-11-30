# Wickdown: The Decisions

Each decision about how the game is built, with the date it was made and the reason for it. The map these decisions shape is in `docs/ARCHITECTURE.md`.

## 2026-11-10: Start again from main

The real game starts again from the main branch. The prototype stays on its own branch, named prototype, to be looked at, not built on.

**Why:** the prototype proved the fight is fun, but its code was written to find that out, not to last.

## 2026-11-10: A rules library at the center

The game is built as `docs/ARCHITECTURE.md` describes. The rules are plain C++ that knows nothing about SDL, files or the clock. Everything else uses them by sending Choices and getting back Events and the View, and one Choice is resolved completely in one call.

**Why:** in the prototype, the screen worked out what had happened by comparing before and after, ran the enemies' turn one enemy at a time, and had to remember what the lamp hides. Keeping the rules apart lets the tests, the bot and the runner use them without a window, and it makes the design's one kind of record work.

## 2026-11-10: Our own random numbers

The rules use our own small random number generator and shuffle, with one stream for each of the design's five, each made from the run's seed and the place where it's used.

**Why:** the standard library's shuffle and number distributions give different results in Visual C++ and in the browser, which would break replays. In the prototype, one generator also served both the fights and the card offers.

## 2026-11-10: The View

The screens and the bot see a fight only through the View, and what the lamp hides isn't in it at all. The tests may read the whole state.

**Why:** the design says the bot sees only what you see. In the prototype, the screen had to remember to hide intentions, and the screenshot script's player read them in the Dark. The tests check the rules themselves, including what the lamp hides.

## 2026-11-10: The screen and the bot may read the catalog

The catalog is every card, enemy, find and discovery, as `content` loaded them. The screen and the bot may read it. The View carries ids, and anything printed on a card or known about an enemy comes from the catalog. What's off limits is the fight beyond its View. This replaces the View carrying names, costs and texts, as first written.

**Why:** a card's name, cost and text are printed on it, so they're no secret.

## 2026-11-10: Small Events

Each Event says what changed and by how much, and the screen reads the View once a Choice is done. Events don't carry a copy of the View, as first proposed.

**Why:** what changed and by how much is enough to animate, and it keeps Events small.

## 2026-11-10: Content in data files

Cards, enemies, finds and discoveries go in JSON files in `data/`, which `content` loads and checks, rather than in C++ tables, as first proposed.

**Why:** the balance runs can change numbers without a rebuild, and an AI writing content fails a clear check rather than breaking the build.

## 2026-11-10: Cards keep their own text

Each card's text is written in its data file, and a check makes sure the numbers in the text match the card's effects. The text isn't made from the effects, as first proposed.

**Why:** a card's words can be written to read well, and the check stops them drifting from what the card does.

## 2026-11-10: nlohmann/json reads the data files

The owner adds nlohmann/json when the data files arrive in Chapter 8.

**Why:** it's one header.

## 2026-11-10: doctest for the tests

The tests use doctest, in `third_party/doctest`, rather than a home-made harness, as first proposed.

**Why:** the contracts are already written with it.

## 2026-11-10: SDL_ttf for text

The card table draws its text with SDL_ttf, from Chapter 17. Until then, the dev screen can use SDL's built-in debug text. Pictures need no new library, because SDL 3.4 loads PNG files.

**Why:** the prototype's line font has capitals only, and card text and discoveries need a real font.

## 2026-11-10: Four additions to the fixed lists

The design's fixed lists gain a heal effect, an effect that calls enemies into the fight, a fixed list of perks, and a fixed list of outcomes for places. Their wording, drafted on this date, is in "Rules for the Rules" in `docs/DESIGN.md`.

**Why:** the design's own examples need them. The Water Flask heals; the Swarm Mother calls Drip Bats; Night Eyes, Canary Cage, Brass Compass and Lucky Carabiner change a rule rather than act at a moment; and camps, traders, caches and discoveries need a fixed set of things they can do.

## 2026-11-10: One tuning table

Every number the design doesn't give goes in one tuning table, `data/tuning.json`, with placeholders until Chapter 27's balance runs. The caver starts with 50 health.

**Why:** the numbers are in one place, and being in `data/`, the balance runs can change them without a rebuild. 50 health is the prototype's number.

## 2026-11-10: Names

The parts are `rules`, `content`, `screen`, `sound` and `platform`, each with its own namespace. The drawing layer lives inside the screen part, as `screen/draw`, in the namespace `screen::draw`. The bot is its own small library, `bot`. The programs are `game`, `tests` and `runner`, which replays records and runs the bot and the balance batches.

**Why:** short names that match the folders and namespaces show which part any piece of code belongs to. Only the screen draws, so the drawing lives inside it.

## 2026-11-10: Shared headers and contracts

The shared headers listed in `docs/ARCHITECTURE.md` change only with the owner's OK, and no one edits a contract to make it pass.

**Why:** the shared headers are where the parts meet, so a change there reaches every part. The contracts are the design's rules written as tests, so changing one changes the game.

## 2026-11-10: Code style

Braces go on their own lines. Types are PascalCase, functions and variables are camelCase, and private members end with an underscore. Files stay under 500 lines. The style is in `AGENTS.md`, with the other standing orders.

**Why:** with one style, code from every instance reads alike, and files that small let an AI instance read a whole file before it changes one.

## 2026-11-10: The game program may use SDL directly, for now

Until the screen part arrives in Chapter 14, the game program draws each fight itself, in SDL's own debug text, so the include check lets it include SDL.

**Why:** every chapter should have something to play, and there's no screen part yet to draw it. When the screen part arrives, the game program goes back to only wiring the parts together.

## 2026-11-19: A save says how its fight began, before its record

Each fight the game saves starts with three lines that say how it began, its foe, its deck and its finds, and then holds its record, just as `Record::toText()` writes it. The runner begins the fight as those lines say. A record on its own, such as the golden record, still replays, with the starting deck and no find. The lines stay before the record until Chapter 16's record holds how the run began.

**Why:** since Chapter 11, a fight can begin with either deck and with a find, and the runner must still replay every save. Keeping the lines outside the record leaves the shared `Record.h`, and the contracts that test its text, as they are.

## 2026-11-19: One of every card follows cards.json

The deck the game offers as one of every card is every card in `data/cards.json`, once each, in the order of their ids, and a save names it as `deck every_card` rather than listing its cards. So adding a card, as Chapter 18 will, changes what an old save with that deck replays. It stays so until the data's fingerprint joins the record.

**Why:** a retuned card already changes what an old save replays, and the fingerprint is what will make such a save say so. Until it joins the record, naming the deck keeps a save short and readable.

## 2026-11-19: Gear has a trigger or a perk

A gear card must have at least one trigger or perk, and `content` refuses one with neither, in the words `docs/DATA.md` gives. The rule was adopted from the first build's tests, in `tests/book`, after the second check found that ours loaded such a card and theirs refused it.

**Why:** a gear card stays in play for the rest of the fight, so one with nothing to do while it's there is a mistake in the data, and Chapter 18's content will want that caught.

## 2026-11-19: The most enemies alive at once is a constant, for now

`MOST_ENEMIES`, the most enemies that can be alive in a fight at once, is a constant in the vocabulary, in `src/rules/Effect.h`, and it's 5. It isn't in `tuning.json`, where `docs/ARCHITECTURE.md` lists the most enemies a fight can hold. It may move to the tuning when the run's numbers do.

**Why:** Chapter 12's contract names it as a constant, and `content` checks a `summon` effect's amount against it, as it checks the Light's effects against `MAX_LIGHT`. The tuning table holds only the starting health and deck so far, and the limit can join it with the run's numbers.

## 2026-11-19: An intention shows how many times an attack lands

Where the lamp shows an attack's number, the intention also shows how many times that hit lands, which is the times of the Damage effect the number comes from. It's `hits` in the `Intention` in `src/rules/View.h`, 1 for an attack that lands once, and the screen says it under the number, as in "hits twice". So the Tunnel Worm's Lash shows its 6, landing twice.

**Why:** the number is what one hit deals, so Lash, which deals 6 twice, looked like half a Crush, though both deal 12, and a player who braced for the 6 took the second hit. Playing the Worm with the starting deck in Chapter 12 found it.

## 2026-11-19: Below half health goes by half rounded down

An enemy's `health_below_half` rule holds when its health is less than half its most health, rounded down, so at 12 of 25 it doesn't, and at 11 it does. It held when twice its health was less than its most, which counted 12 of 25 as below half. The rule was adopted from the first build's tests, in `tests/book`, after the second check found that ours and theirs planned different moves for an enemy at 12 of 25.

**Why:** the design rounds every half down, as Bleed's halving does, so below half should go by the same half. Every enemy in the data with the rule has an even most health, so no fight in the game changes.

## 2026-11-19: A chance has at least two picks, weighted 1 to 99

A chance in `enemies.json` has at least two picks, each with a weight from 1 to 99, and `content` refuses one with fewer, or with a weight above 99, in the words `docs/DATA.md` gives. It allowed a single pick, and weights up to 999. The rule was adopted from the first build's tests, in `tests/book`, after the second check found that ours loaded such chances and theirs refused them.

**Why:** a chance with one pick always makes the same move, which is that move written the long way round, so it's a mistake in the data, as Gear with nothing to do is. A chance's weights only compare its picks with each other, and 1 to 99 says that as well as 999 does.

## 2026-11-19: The dev screen saves the record so far, and the runner's events command replays it

The dev screen's Save button saves the fight as the game saves a finished one, saying how it began, in a file named after its foe, its seed and how many choices it holds, such as `crawler-7-dev-12.txt`. `runner replay` still prints a hash only for a fight that's over, and `runner events` replays any save as far as its choices go and prints every event, with each hit's and Guard's parts, and then how the fight stands.

**Why:** the record so far is usually of a fight still going, and a hash of that would prove nothing, as the runner check says. A bug found on the dev screen needs its events to be seen, and the choice count in the name keeps two saves of the same fight apart.

## 2026-11-19: An intention names its move where the lamp shows it in full

An intention carries the id of the move its enemy has planned, `move` in the `Intention` in `src/rules/View.h`, where the lamp shows the move in full: in the Bright, and in the Dim with SeeIntentionsInDim, where its number shows, a Trick's too, though it has no number. Elsewhere it's empty, as the number is. Under the number, the enemy's box shows the move's name, from the catalog, and the number's parts, as in "Swoop 3 + Might 2".

**Why:** the design's example names the move, and the screen shouldn't guess which move is planned, which the View didn't say. The name would give the move away, so it's hidden where the number is. The Canary Cage shows intentions in full in the Dim, so it shows the move there too.

## 2026-11-20: One canvas that every screen draws through

From Chapter 15, every screen draws through one drawing layer, `screen::draw::Canvas` in `src/screen/draw/Canvas.h`, and never with SDL itself. It's a shared header, held to its hash as the rules' ones are, and the tests may include it, since it holds nothing from the rules or SDL. The game hands a screen the real canvas, which draws in the window with SDL and SDL_ttf, and a test hands it the recording canvas in `tests/contracts/RecordingCanvas.h`, which records each call as it was made. Each canvas measures and wraps text itself, by the rules `Canvas.h` states, and the checks in `tests/contracts/TextCheck.h` hold any canvas to them, with its own widths. Text with SDL_ttf arrives with the canvas, in Chapter 15, rather than with the card table in Chapter 17, as first written.

**Why:** from Chapter 16, three builders work at once, each in a working copy of its own, and two of them draw on the screen, so they need one drawing layer, frozen, before they start, or each would write its own. A screen that draws only through an interface can be tested without a window.

## 2026-11-20: The canvas works in whole game units, with five sizes of one font

A box and a point on the canvas are in whole game units. Text is Roboto Mono, in Light or SemiBold, at five sizes, Tiny, Small, Medium, Large and Huge, which are fonts of 15, 20, 25, 35 and 50 units. A picture is named by the path of its file among the game's pictures, without `.png`, as in `enemies/pale_crawler`. The recording canvas measures every character as 3/5 of its font's size wide, and a line as 4/3 of it tall, rounded down.

**Why:** whole numbers let a test compare what was drawn exactly. A few fixed sizes keep two builders' screens alike, and let the real canvas open each font once. Every character of Roboto Mono, in both weights, is 1229/2048 of its size wide, with no kerning, and a line is 2701/2048 of it tall, so the recording canvas measures text as the real one will, near enough that a screen laid out in a test is laid out the same in the game.

## 2026-11-20: The screen part's folders keep two builders apart

The screen part has a folder for each set of screens, with a namespace of its own: `src/screen/debug`, `screen::debug`, for the game's debug screens; `src/screen/run`, `screen::run`, for the run's screens; and `src/screen/table`, `screen::table`, for the card table. Each folder lists its own files in its own `CMakeLists.txt`, with `target_sources()`, and so do their tests' folders, `tests/screen/run` and `tests/screen/table`. What every screen shares, the words for a fight, is at the top of the part, in `screen`.

**Why:** from Chapter 16, one builder works on the run's screens while another works on the card table. With their own folders, lists and namespaces, neither touches a file of the other's, and their names can't clash when the two are merged.

## 2026-11-20: The game hands the screens what only the rules' own headers say

The screens may include only the rules' shared headers, as `docs/ARCHITECTURE.md` has it, so what the debug screens took from the rules' own headers, the game program now hands them: the choice of fight's options, and the fight they start, from `rules/StarterFight.h`, which `src/game/FightOffer.cpp` puts into the choice's words; the line saying how a fight began; and `rules::eventLine()`, from `rules/Describe.h`, with which the dev screen writes each event as the runner prints it. The screens turn clicks into what they ask, and the game program's `game::DebugFight` keeps the fight, makes its Choices, starts fights and saves them, as the wiring between the parts. It still uses SDL, for its events, its seeds and its log, but it draws nothing.

**Why:** the screens see the rules only where the parts meet, so a change to the rules' own files never reaches them, and the choice of fight and its saves are the game's until the run arrives, in Chapter 16. A dev screen whose lines differed from the runner's would make a bug found there harder to follow in the runner.

## 2026-11-20: Naming an enemy is the screens' job

What the player calls an enemy, as in "left Drip Bat", was screen::enemyName(), in screen/EnemyName.h, made from the View and the catalog, and its tests are in `tests/screen/EnemyNameTests.cpp`. It was rules::enemyName(), in a header of the rules' own, rules/EnemyName.h, which the screens may not include, so the screens took a copy of it, and with the owner's OK the rules' copy, and its header, went, and its tests moved to the screens' copy, every check of them kept. From Chapter 28 it's the words part's, `words::enemyName()`, in `src/words/Words.h`, which the runner's show says too, as `docs/WORDS.md` says, so with the owner's OK the screens' copy and its header went, the screens call the words part's, and the same tests hold it.

**Why:** only the screens name enemies, and every screen that shows a fight needs to, the card table's too. The rules' copy was there only so the tests could reach it, before they could include the screens, and two copies would drift apart.

## 2026-11-20: The tests may draw the screens, and the real canvas has a harness of its own

The tests may include the screen part, so a screen's test draws it on the recording canvas, as `tests/screen/FightScreenTests.cpp` does, though nothing of the drawing layer but `Canvas.h`. A screen's header names SDL's event as `union SDL_Event;` rather than including SDL, and the fight's screen takes presses and releases at points too, so its test needs nothing of SDL. The real canvas is checked by a program of its own, `canvas_tests.exe`, in `tests/canvas`, which the include check treats as a part of its own, allowed the drawing layer and SDL, and the contract's checks in `tests/contracts/TextCheck.h`.

**Why:** a screen can be tested without a window only if the tests can reach it, and the tests stay console programs that see nothing of SDL. The real canvas wraps text its own way, as `Canvas.h` lets it, so the contract's checks must hold it to the rules too, and only a program that may use SDL can open its font.

## 2026-11-20: The real canvas

The real canvas, `SdlCanvas`, draws with SDL's renderer in game units, which the platform's window scales to fit, and its text with SDL_ttf, measuring with Roboto Mono's own widths, which are exactly the recording canvas's, and its lines, which are within a unit of the recording canvas's. Each line of text it draws once, in white, and keeps ready to draw in any color, until it's gone undrawn for 120 frames. It finds a picture as a PNG file in `assets/pictures`, by its name, looking for each once until Chapter 24, which reads it through the assets and tries a missing one again, and draws a missing one as a dark box with a dim edge and its name in the middle. Its lamplight is black, laid over the screen as a grid of triangles, each corner as see-through as the lamp leaves it lit: at 10 the screen is as it was, and as the Light falls the whole screen dims, by up to a third, and the dark closes in from the edges, to near black at the corners in the Dark. The game's apps are `CanvasApp`s, from the drawing layer, which hand each frame the real canvas, so only the drawing layer and the platform's window draw with SDL. Text is drawn at the game's own sizes, and scaled with everything else when the window is bigger.

**Why:** drawing text afresh every frame is slow, and a screen draws the same lines frame after frame. Measuring with the font's own widths keeps the real canvas's wrapping true to what it draws, and since they're the recording canvas's widths, a screen laid out in a test is laid out the same in the game. The lamplight follows the design's screen that "dims and closes in at the edges", and no Light lights any point more than a higher one, as `Canvas.h` asks. Text drawn at the window's own size would be sharper in a big window, and can come later, behind the same header.

## 2026-11-20: The fight's debug screen shows the lamplight on the cave behind it

The fight's debug screen fills the screen with the cave, a warm, dark brown, and lights it by the fight's Light before it draws anything else, so the cave dims and closes in as the lamp burns down, while the numbers, cards and buttons stay clear.

**Why:** every chapter should have something to play, and the lamplight is part of Chapter 15's drawing layer, though the screen that dims with the Light is the card table's, in Chapter 17. Lighting only the cave shows it without making the debug screen hard to read in the Dark.

## 2026-11-26: One Sound that every screen plays through

From Chapter 20, every screen plays its sounds through one interface, `sound::Sound` in `src/sound/Sound.h`, as it draws through the Canvas. The game hands a screen the real sound, the `MixerSound` in `src/sound/MixerSound.h`, which plays through SDL3_mixer, and a test hands it the recording sound in `tests/contracts/RecordingSound.h`, which keeps each request in order. A Sound only plays: it returns nothing, so no screen can act on it, and nothing in `rules`, `content` or `bot` can see it. Its four headers, with `Cues.h` and `Mood.h`, are shared headers, held to their hashes, and the tests may include them, since none holds anything from SDL. The real sound can mix into memory, with no audio device, so the tests play it there and read back what it played.

**Why:** a screen that plays only through an interface can be tested without speakers, just as one that draws only through the canvas can be tested without a window. Sound never changes a game, so it mustn't be able to answer anything back. Mixing into memory is how a test can show that a missing file stays silent, not just that nothing failed.

## 2026-11-26: Every cue is named as its file is

Each of the Sound Engineer's 57 cues is a `sound::Cue`, its folder and its name together, as `Cue::UiClick` for `ui.click`, and `CUES` gives each one's name and its file, from the assets folder, as `sounds/ui/click_01.wav`. The music isn't cues: each place's four layers are `music/<place>/<layer>.ogg`, as the Composer named them, and `Mood.h` names them. What plays each cue is said beside it in `Cues.h`, in the words of the events: each event's cue is played by the screen that shows it, as the event's beat starts. Where the deliveries were silent, these were decided: a hit on an enemy is heavy from `HEAVY_HIT`, 10, all its parts together; a hit that cost no health is `combat.hit_blocked` on an enemy and `combat.blocked` on the hero; an enemy's move plays the cue of its kind, and the Guard it gives plays nothing more; a Gear card's play is carried by `cards.gear`, a refill by the shuffle after it, and a fall in the Light to 0 by `lamp.out` in place of `lamp.down`; a status plays only as it's gained; a Bleed's damage is `status.bleed_tick`; the run's silver, health and lamp play their cues by which way they change; and an event that no cue names, such as StaminaChanged or Discovered, plays nothing.

**Why:** the brief and the deliveries name each cue by its file, so a cue and its file can't drift apart, and the tests can check every file against its name. The screens play the events, since only they see them, and the sound part knows nothing about cards.

## 2026-11-26: The mood follows the Light the player sees

`moodAt()` makes what plays beneath everything, at a place and a Light: the music's layers, as the Composer's brief gives them, the base alone in the Dark, the pulse from 1, the harmony from 4 and the melody from 7; the zone's ambience at every Light, the deep's for the boss, and none for the title; the lamp's hiss, at 100 percent of its level from 7, 71 in the rest of the Bright, 50 at 2 and 3, 32 at 1, and stopped at 0; and the flicker in the Dim. In a fight the Light is the one the card table shows as it plays out the events, and elsewhere the lamp's level. The title, in no run, has no ambience or hiss, and plays at full Light. Each layer plays at the Composer's own level, on or off, fading over a second, and the hiss steps at once, under the lamp's own cue. The game starts with the effects at 80 and the music at 60.

**Why:** the brief's table says which layers play at each Light, and the Sound Engineer's scenes step the hiss down 3, 6 and 10 dB as the lamp burns, and stop it as `lamp.out` starts, whose flare covers the join. The Composer made the Dark's base quiet in its own mix, and the boss's louder on purpose, so the game adds no level of its own. The cave doesn't change as the lamp dims, so the ambience stays, and in the Dark it's most of what's left. Following the shown Light keeps the music in step with the lamp the player sees burn down.

## 2026-11-26: Every picture is named as its file is, and drawn at its own shape

From Chapter 21, the game's pictures are the paintings Codex made to five orders, kept in the book's evidence: 46 of the first build's, as they were, and the 57 of the fifth delivery. They're in `assets/pictures`, named as the Canvas names them: `caver`, `title`, `caves/<cave>`, `cards/<card's id>` and `enemies/<enemy's id>`, the orders' `art/creatures` being `enemies`, as the data and the screens name them. `src/screen/Pictures.h`, a shared header, lists all 103, each with its size, as the orders give it, and whether it has a background: the caver and the enemies are cut out, standing on their bottom edges, and the cards, the caves and the title are painted to their edges. A mended card shows its card's picture, and a mended form that two cards name shows the first's, by id. The flooded middle's cave is `middle`, as the orders name it, and the boss's fight has `boss` behind it, whatever its zone. Every Canvas draws a picture at its own shape, fitted inside the box it's given, as `fittedBox()` in `Canvas.h` says: as big as fits, in the middle across, and on the box's bottom edge, so a figure stands on the floor its box's bottom is. A missing picture is still the whole box, labeled with its name, since a canvas that doesn't have it doesn't know its shape.

**Why:** the orders and the data name every picture, so the list, the files and the tests can't drift apart, and the picture check holds the files to the orders even if the list is wrong. Stretching a painting spoils it, and the card table drew every picture stretched into boxes of other shapes, so fitting is the canvas's job, once, and a screen that wants a picture to fill a box gives it a box of that picture's shape, from its size in the list. Standing a fitted picture on its box's bottom keeps every cut-out figure on the floor, and changes nothing for a painted picture in a box of its own shape.

## 2026-11-26: A picture's pixels are checked with SDL, in the real canvas's harness

The picture check is a CMake script, like the other checks, and CMake can read a PNG's header but not unpack its pixels. So it checks every file's name, its size, and that a cut-out figure's PNG can be transparent, and the real canvas's harness, which may use SDL, reads every picture in the list pixel by pixel: a cut-out one has fully transparent corners and a fully opaque pixel on its bottom row, and a painted one no pixel that isn't fully opaque, as the orders define them. The tests, which may not use SDL, read each file's header.

**Why:** the orders define a background by its pixels, and only SDL, of what the project has, can read them. The harness already reads back pixels with SDL, so it's where pixels are checked, and every build runs it.

## 2026-11-26: The documents keep up with the code, by a check

From Chapter 22, the rules for the documents are in `docs/DOCS.md`, and the docs check, `tests/CheckDocs.cmake`, holds the project to them: every source file opens with a comment whose first sentence says what it's for; every folder in `src/` with a source file of its own has a `README.md` with the same four headings, the last listing its files; the map of the code, `docs/MAP.md`, is written by the check from those first sentences, never by hand; every name in code font in a document is one the project has; and a fresh instance's first read is `AGENTS.md`, at most 200 lines, and then the handover, `docs/HANDOFF.md`, at most 100, which is brought up to date at the end of every session. The rules leave out the folders of `tests/`, which the map covers, and `docs/reviews/`, which is history. A name counts as the project's if its code or data has it, comments and strings included, or it's a path the project keeps, so a name that's gone is written without code font.

**Why:** the game is tens of thousands of lines with its tests, and `AGENTS.md` had grown to more than 600, so the documents drifted from the code, and every session read all of it. A part's README and the map let a session read only what its job touches, and a check that fails on a stale line keeps what's read true, as the other checks keep the standing orders, rather than anyone's memory.

## 2026-11-26: An older run's save is set aside, never replayed

From Chapter 22's review, the owner's decision: a rule change that can change a replay raises `RULES_VERSION`, so the record's version goes up, now to 3, for the camp's refused trim at full Light and the cache's silver. A run saved by another version is set aside before any of its choices is made, with a message that says why, and the title offers a new expedition. The old save stays in the saves folder, renamed run-<seed>-version-<its version>.txt, so the new run's save doesn't replace it. The golden records are made again under the new version, and a run's record made before the change is kept, in `tests/records/old`, to show it's set aside. Each save is written whole beside its file first, and takes its place only once it's written and closed, so a save that fails leaves the one before it as it was.

**Why:** a record from an older version could pass the version and data checks and then go wrong part way, or worse, replay to a different run. Replaying old choices under the rules they were made with would mean keeping every old rule, so the version says when a save can't be trusted, and renaming keeps the player's old run rather than losing it.

## 2026-11-27: Only the platform and the game know where the game runs, and the screens learn it from one Device

From Chapter 23, `platform::inBrowser()`, in `src/platform/Browser.h`, is the only place in the game that knows it runs in a browser, and only the platform and the game may include it, as the include check holds them. The screens learn what the browser changes from a `screen::Device`, in `src/screen/Device.h`, which the game hands them: `canQuit`, `fullScreenKey`, `soundWaitsForClick` and `uprightNote`, each as Windows has it unless a browser changes it, so a Device made with none set is Windows'. The title gets it in `TitleInfo`, and answers Escape and the other keys itself, with `escape()` and `key()`, asking `Quit`, `LightLamp` or nothing, where before the game closed itself on Escape at the title. In a browser the title opens in the Dark, and its first click or key asks `LightLamp` and nothing more; it has a Full Screen button, which asks `FullScreen`; and a window taller than it's wide shows only the note, "Turn your phone sideways, or make the window wider", since a browser can't tell a phone from a narrow window, from `showsUprightNote()` and `drawUprightNote()`. A browser keeps only `run.txt` and `settings.txt`, in the page's local storage, and the game makes none of its other saves there. On Windows, F11 switches full screen, which it didn't before, as `fullScreenKey` says Windows has a key for it. The rules for both are in `docs/PLATFORM.md`.

**Why:** a screen that asked which computer it's on could be tested only on the one it was built for. Handed one struct, the same screen can be tried on both devices, and on made-up ones that change one field each, so each field is seen to change only what it says. Escape at the title moved into the title for the same reason: the tests can't reach the game. The page's local storage answers at once, which the game needs, since it reads its saves as it starts; a browser has no runner, so the logs and records the runner reads would only fill it.

## 2026-11-27: A mouse and a finger are one pointer, and every screen is Pointed

From Chapter 23, the platform turns SDL's mouse and touch events into one pointer, in game units, and no screen tells a finger from a mouse. A tap is a click, and a drag is a drag. Whatever pointing explains, a press held for `Pointed::LONG_PRESS_TIME`, 450 milliseconds, without dragging, explains too, and isn't a click. Every screen is a `screen::Pointed`, beside `Audible` for the screens that play, so the game calls `leave()` on whichever shows when a finger lifts, after its release, the mouse leaves the window or the page, or the phone turns upright: the screen puts away what pointing explained or lit, and ends no press, which only its release ends. The title and the run's screens of buttons take the pointer's moves in game units, with `point()`, as the card table already did. The contract's long press is named `LONG_PRESS_TIME`, not `LONG_PRESS`, since a member of a screen's base would hide the card table's own `LONG_PRESS`, in `Timings.h`, inside the table: the table keeps its own, and the contract's tests hold it to the contract's.

**Why:** the screens already took presses and releases in game units, so a finger needed only what a mouse gives for free: a way to explain without hovering, and a word for the pointer going away, which the screens had each read from SDL's events, a finger's lifting by a mouse button's id. Saying it once, on what every screen is, lets the game tell whichever shows, and the tests try it without SDL. Ending no press on leaving keeps a tap a click, since a finger's release comes just before it lifts.

## 2026-11-27: Every check makes its folder whole, and the pixel test of the pictures is the contract's

The drawing, picture, length, whole numbers, views and include checks make the folder they're given whole, as the contract and docs checks do, so `-DROOT=.` works by hand as a whole path does. Before, they read nothing given `.`: the drawing check found no screens, the picture check no pictures, and the length, whole numbers and views checks no code, and each failed, but the include check passed, having checked 0 files. Now the include check fails when it finds no file to check, as the others do. In Windows PowerShell 5.1, `-DROOT=.` even reaches CMake as an empty ROOT and a `.` apart, and a whole folder made from an empty one is the folder the check is run in, so either way works now. The real canvas's harness's test of every picture's pixels, `tests/canvas/CanvasPictureFileTests.cpp`, is held to its hash with the contract's other files, as it checks what the art orders define and the contract's own tests can't read.

**Why:** a check that passes or fails for where it's run from, rather than for what it finds, can't be trusted by hand, and one that passes having checked nothing is the worst of them. The pixel test is half of what the art orders ask, since the picture check reads only each PNG's header, so leaving it out of the hash list let it be weakened unseen.

## 2026-11-27: The game's apps do what the device needs, once, for every screen

From Chapter 23, both of the game's apps, `RunGame` and `ProblemApp`, are `game::DeviceApp`s, in `src/game/DeviceApp.h`. A DeviceApp asks `platform::inBrowser()` once, as it starts, for the `screen::Device` and for the saves the game makes, and does for every screen what the device needs: F11 on a device with a key for full screen, `leave()` on the screen that shows when `platform::pointerLeaves()` says the pointer has gone, both the one that took a finger's release and the one that shows after it, and the note while the window is upright. The platform tells the app the window's size in pixels, with `App::resize()`, as the window opens and each time it changes, since the game can't measure the window itself, and `platform::switchFullScreen()` switches the window an event came to. The screens no longer read that the pointer has gone from SDL's events, nor tell a finger's release by its mouse's id. The names a browser keeps are the platform's, in `platform::keeps()`, which the game's `RUN_SAVE` and `SETTINGS_SAVE` are held to by a `static_assert`, since the platform may not include the game. The title in the Dark lights only at a whole click, a press and its release, or a key, so a release left over from before the page had the pointer lights nothing, and a press begun in the Dark clicks nothing once it's lit. A long press held as the pointer leaves explains nothing more until the pointer moves or presses again, as pointing doesn't.

**Why:** what every screen needs from the device said once, in the game, keeps the screens to their Device and their `leave()`, as the contract asks, and the practice fights and the list of the data's problems get it too. The window's size from the platform is there before the first frame, which a page held upright at the start needs. Tied by a `static_assert`, the two lists of the browser's saves can't drift apart.

## 2026-11-27: The browser's build is judged by what it does, and takes the shared code as it is

From Chapter 24's contract, `docs/WEB.md`: the browser's build is made with Emscripten 7.0.0, its own SDL3 and SDL3_ttf and our SDL3_mixer, by a `web` preset that's listed only where Emscripten is set up, and that `.\check.ps1` builds after the three Windows ones, setting Emscripten up itself without emsdk_env.bat, with its cache only read; without Emscripten, it says plainly that the web was left out, and why, and passes for Windows. The test programs and the runner are built for Node, and in Chapter 24 CTest runs the runner and the book's tests there; the tests and the real canvas's harness follow in Chapter 25. What the title needs, every file in the page's folder but its folder named later, comes to no more than 15 MB as a server sends it, measured by `tests/CheckDownload.cmake`, whose own cases are the contract's. The pictures' copies for the browser are PNG, WebP or JPEG, half their pictures' size, the title's and the caves' at 1280 by 720, with their backgrounds. The two saves are kept in the page's local storage under wickdown/, so the sister game's never meet them. The web changes only what's the web's; anything else it needs is written up in `docs/WEB-CHANGES.md`, and the owner decides. The contract writer's first five write-ups are there, and the owner's answers: the drawing layer and the sound reach their files only through a new shared header, `src/platform/Assets.h`, made by a shared builder before the web's, so a picture not ready is tried again, one not drawn in 600 frames is let go, and a place's music is asked for ahead and opened once it's ready; the two differences found in Node are Chapter 25's.

**Why:** no one on the game has built for the browser, so the contract holds the builder to what a person can check, not to a way of making it. A reader with Windows alone still gets a pass from the one command, told the web was left out. The shared code kept every picture, opened every sound at once and read only PNG, so the browser's needs were settled once, in one header the platform gives, rather than by the web reaching into the canvas and the sound. A limit that's measured by a script, with its own planted cases, can't drift into a guess, and a megabyte counted as the other documents count it keeps 15 MB the same number everywhere. Copies the browser decodes itself, at the sizes they're drawn at, are what a phone can carry; halving keeps every shape, and the pictures that fill the screen keep the game's own size. Keeping the web to its own files, and writing up the rest, keeps the Windows game exactly as it was while the browser's is made.

## 2026-11-27: The assets on Windows, and the canvas and the sound through them

From Chapter 24, as the owner answered the first three write-ups in `docs/WEB-CHANGES.md`: Windows' side of `src/platform/Assets.h` is `src/platform/Assets.cpp`, where every asset is ready, asking for one does nothing, and a picture is its PNG, read with `SDL_LoadPNG()`; the browser's side is the web's, built in its place. The real canvas reads every picture through `platform::loadPicture()`, and the views and saves check fails on SDL's picture-reading functions anywhere but the platform. It keeps a picture with the last frame it was drawn in, looks through them all at every `startFrame()`, and lets go of one not drawn in any of the 600 frames before, `PICTURE_FRAMES`; one it couldn't load it tries again once a frame, however often it's drawn in it. The real sound's files are in `src/sound/MixerFiles.cpp`: each cue's file and the title's music are asked for as the sound is made, and as the mood is set, the music of the place it names and of the place after it. Each file is opened once, when it's ready, a place's four layers together, outside the mixer's lock, and given to its track, and started if the mood wants it, with the lock. A loop that comes late starts as it would have: an ambience fading in, the hiss, and the flicker after its first wait. `MixerSound::missing()` is made from where each file is, in the old order.

**Why:** the owner's answers said what the canvas and the sound do, and these are the choices that were left. Trying a missing picture only once a frame means one missing on Windows, which was looked for once before, isn't looked for every time it's drawn in a frame, and it loses nothing in a browser, where a picture arrives between frames. Looking through the pictures every frame lets each go exactly when the rule says, as the contract's test checks, and costs little, since only the pictures drawn lately are held. Asking for the named place's own music, as well as the next's, means a run carried on in the deep, whose place before was never named, still gets its music. Decoding a file whole takes a while, so it's done with the mixer unlocked, which is safe because no track has a file until it's open. On Windows every file is ready, so the sound opens every one as it's made, in the same order, and the game plays exactly as it did.

## 2026-11-27: The browser's page fetches what the title needs itself, and the rest as the game asks

The browser's build, from Chapter 24, makes the game a page of its own, `src/platform/Page.html`, with the program, Wickdown.js and Wickdown.wasm, beside it, and no file packaged by Emscripten. The page fetches what the title needs, the data, the font and the title's painting, at once, alongside the program, counting their bytes to show how far the download has got, and writes the data and the font into the program's own files, in /wickdown, before the program starts. It fetches nothing from its folder named later until the platform tells it the first frame was shown; then the title's music, which the first click needs, and from then on whatever the platform's assets are asked for, a few at once, pictures first. A sound's file is written where the game opens it; a picture's copy is kept as it came and decoded by the browser only when the canvas asks for it, its pixels kept until the canvas takes them. The page starts its audio while the browser handles the first click or key, and SDL plays through it. The two saves are the page's local storage, each byte kept as a character. Every copy of a picture is a WebP, made by `tests/MakeWebPictures.py` with Pillow. The browser's side is in its own files, chosen by the platform's `CMakeLists.txt`, and in the few lines the two builds share it's chosen by `__EMSCRIPTEN__`; the Windows builds compile the same files with the same commands as before.

**Why:** a package of Emscripten's own is fetched whole before the program starts, and can't show its progress with the program's, nor leave the pictures out; fetching each file by the name the game opens it at keeps the title's download to what it needs, about 1.5 MB as a server sends it, and lets the network log show nothing from later before the title. Decoding a picture only when it's drawn, and keeping only its compressed copy after, lets the memory fall as the canvas lets pictures go. A page's audio can start only while the browser handles a person's input, and SDL's opens a frame later, so the page starts it first. Pillow is on this computer already, and as WebP the 103 copies come to 4,276,310 bytes, where the pictures as delivered are 162,267,577.

## 2026-11-27: The same game on Windows and in a browser, proved by the one command

From Chapter 25, `docs/SAME.md` holds the rules. CTest runs all four programs in Node in the web preset, and every case passes in both builds, so the counts are the same: Chapter 20's two cue and music cases take a path from the assets folder as text, the harness makes its folders with the standard library, our own saves test takes a folder away as Node allows, the real canvas measures as on Windows, and the programs that run in Node are given the platform's files side of the assets, the page alone the browser's. A check named `no_decoder` holds the page's code to having none of SDL's picture-file readers, by their own messages. A run saved in a browser, with the hash the game says in its log as it saves, is a golden record, so every preset replays it, and the runner check fails without one. The same-order check, `same_order`, fails on anything two standard libraries may order differently in the rules, the content, the runner and the bot: unordered containers, the library's shuffles, samples and distributions, `std::rand` and its kind, sorts that aren't stable, heaps, `std::hash`, containers keyed by a pointer, and `using namespace std`. Content never lets the JSON library throw, so the page is built without catching. Every switch on an enum names its cases, and Escape on the title in the Dark lights nothing, as the owner answered entries 6 and 7 of `docs/WEB-CHANGES.md`.

**Why:** a difference between the builds that's allowed, case by case, is one nobody checks again, so none is. Each failing case in Node was a way of reaching files that Node on Windows answers differently, and the plain way works in both. The page's code already holds SDL's copy of stb_image, which SDL's own pixel conversions link, so the check looks for the readers of a picture's file, which only a mistake would link. The golden records already replay to one hash in every build, and a run saved by a real browser, kept beside them, ties that hash to a browser's, not only to Node's, on every build after. Pointer keys and heaps order things by where they are and how a library builds them, as surely as an unordered container does, so the check names them too; names must be written with their std::, so a text check can find them, and stable sorts, ordered containers keyed by a value and the standard's fixed generators are all a game needs. Content already reads with the SAX parser and checks each value's kind, so keeping exceptions off in the page costs nothing, and the contract's cases show it in both builds. The owner's choices make the web's build hold every default warning as an error, and keep a browser's title from lighting silently.

## 2026-11-27: How the same game was built: the assets chosen as a program is built, light hinting, and a run played in Edge

Chapter 25's builder, to `docs/SAME.md`. In the browser's build, the two sides of `src/platform/Assets.h` are libraries of objects of their own, `platform_page_assets` and `platform_file_assets`, and the platform's library holds neither: `wickdown_page()` gives the page the browser's, and `tests/CMakeLists.txt` gives `tests`, `book_tests` and `canvas_tests` Windows'. The runner reaches no asset, so it's given none. The fonts the real canvas measures with are lightly hinted, `TTF_HINTING_LIGHT`, as the ones it draws with already were, so a line measures the same in Node as on Windows; at a pixel a unit, text is drawn with them, as before. The harness's own tests make their folders through `madeFolder()`, in `tests/canvas/CanvasHelpers.h`, with the standard library. The same-order check reads every name from the standard library on a line, std:: and any namespaces after it, and judges it by its last piece, so std::ranges::sort and std::pmr::unordered_map are found as surely as std::sort; a container's key is its first template argument, read across the lines after it, and a smart pointer counts as a pointer. The no-decoder check reads the .wasm's text with CMake's file(STRINGS). The page starts its audio at no Escape, as the title lights at none. At the lead's yes, the list of the data's problems says, where the game can't quit, to fix the data and reload the page, not that Escape closes it, by `screen::debug::problemNote()`, which `tests/screen/ProblemListTests.cpp` checks on both devices; and the runner check says a folder with no run's record on one line. The run saved in a browser was played in headless Edge 158, muted, on the page served on this computer: seed 2427993167, through its first fight, two more fights, a discovery and a camp, 40 saves, each with its hash in the console.

**Why:** a library of objects is linked whole into whatever it's given to, so neither side can be left out, or taken in by the wrong program, by the order a linker reads libraries in; and the choice is in the web's CMakeLists.txt files, as `docs/SAME.md` asks, with no code testing what it's built for. Light hinting met "The Text" on both builds at once, as the contract writer's unhinted fonts did, and keeps text drawn at a pixel a unit as crisp, top to bottom, as at any other scale. A name judged by its last piece can't slip past the check in a namespace of the standard library's own, and a page that made an AudioContext at Escape left one waiting, suspended, that nothing could start.

## 2026-11-27: Codex's review of Part 4: a touch called off, the title shown, and the page checked in Edge

The fixes for `docs/reviews/part4.md`. The platform holds a finger's release back, in `platform::TouchRelease`, until SDL says whether the finger lifted or its touch was called off, as SDL's browser port sends the release first either way; a touch called off reaches the app as `App::cancelPress()`, and the game calls `cancelPress()` on the screen that shows, every screen being a `screen::Pressable`, the screens' own header, since `Device.h`'s `Pointed` is shared. After each frame the platform tells the page what it showed, `App::shows()`: the page hides its download at the first frame of any kind, fetches nothing from later before the title's first, and starts its audio only at a click or key on the title in the Dark. Its script is `Page.js`, put into index.html by `MakePage.cmake`, so `Page.html` stays under 500 lines. A file the page couldn't keep is caught with one that couldn't be fetched, and its place in the queue is given back whatever happened; decoded pixels the canvas stopped asking for are let go after 600 frames, as the canvas lets a picture go. The card table plays on in `FightScreen::playOn()`, and the mood is set in each app's `carryOn()`, which runs whether the note shows or a screen. The title says when keeping the volumes failed, until a keeping works, and, lit, that its music is on its way while it is. The page carries the font's licenses in later/licenses. The same-order check reads each name from where its std starts, across line breaks, and knows aliases of pointers from every file it reads. The no-decoder check is run on the tests' .wasm too, which must hold both readers. The browser check, `tests/CheckBrowser.mjs`, run by `.\check.ps1` where Edge is installed, serves the page itself and plays a new expedition simply, taking none of the cards any place offers, a discovery's among them, and starting again from a new expedition if a run ends first, as one the hero dies in does.

**Why:** a release can't be taken back once a screen has made a choice of it, so the platform must know which it was first, and SDL says so in the very next event; a screen of its own interface keeps the shared header as it is, and makes every screen answer a cancel. A frame of the note, or of the data's problems, is no title, and only a click on the title in the Dark is one the game counts, so the page asks no more. Playing a fight out where it's drawn stopped it when it wasn't; carrying it on every frame keeps the table and the music together either way. A browser check that plays its own run, from whatever seed it's given, needs no hand to make it, and proves on every run of the one command what the browser's golden record proved once.

## 2026-11-27: A bot that sees what a player sees, and plays batches by seed

From Chapter 26's contract, `docs/BOT.md`: the bot, `src/bot/Bot.h`, a shared header, picks one of the legal Choices its caller gives it, with `bot::chooseInFight()` from a fight's View or `bot::chooseInRun()` from a run's, and the catalog, by ten named rules of thumb, weighed in order, and leans on named cards with `bot::Leanings`. The run's View moved from `src/rules/Run.h`, a front, to a shared header of the View's kind, `src/rules/RunView.h`, which Run.h includes, and `DARK_EXTRA_DAMAGE` from `src/rules/Fight.h` to `src/rules/View.h`, so the bot reads a run and counts the Dark without a front. The fronts list their legal Choices, `allowed()`, in a fixed order, what takes nothing first. The runner's `batch` command plays runs from a first seed with no window, each run's seed the first plus its place, writing a line for each run, its record and a summary, and stops a run with no legal Choice, or a fight past 100 turns or 1,000 choices in a turn, naming it, and goes on; `playing.txt` holds the seed being played, so a crash leaves it. A golden batch of the first ten seeds holds the bot to the same game in every build.

**Why:** the bot must be fenced to what a player sees, as the design says, and the include check can only hold it to headers it may name, so the run's View needed one of its own. A list of the legal Choices made by the fronts, in one order, gives every caller the same list, so the same View gives the same Choice, and the rules' ties fall to what changes least. A fight whose turn never ends would never reach its 100 turns, so a batch that runs while nobody watches stops that too. Records are what the runner already replays, so a batch's runs are records, and a crashed one is its seed, which plays it again.

## 2026-11-27: How the bot was built: every list from canApply(), each rule a function, and a batch that writes as it goes

Chapter 26's builder, to `docs/BOT.md`. Each front's `allowed()`, in `src/rules/Allowed.cpp`, tries every Choice its phase could make, in the order Fight.h and Run.h give, and keeps those `canApply()` allows, so the list and the front can never disagree. The bot's fight rules are in `src/bot/Bot.cpp`, its run rules in `src/bot/RunRules.cpp`, and what they count in `src/bot/Count.h`, as "How It Counts" gives it; each rule is a function that picks a place in the legal list or nothing, weighed in the order of `bot::RULES`, ties to the first. Where the counting left a choice, an enemy's strongest attack is each Attack move's damage with, in the Dark, `DARK_EXTRA_DAMAGE` on each of that move's own hits, and the most of those; an Attack whose number doesn't show counts as the strongest attack, whatever the Light; and at a camp, hurt, the bot rests or else lets the camp rule pick nothing. The runner's batch is in `src/runner/Batch.cpp`, each run in `src/runner/BotRun.cpp`, and the data loaded by `src/runner/Data.cpp`, which every command now uses, `run --data` among them. A batch writes each run's record before its line in `runs.txt`, flushes each line, and takes away a `summary.txt` left by an earlier batch as it starts; a run whose front refused the bot's Choice is stopped as stuck; an option named twice, but `--take` and `--never`, is refused. The golden batch was made with the Release runner: of seeds 1 to 10, none won, two ended on level 9 and eight lost to the boss.

**Why:** a list made from `canApply()` can't drift from the rules it lists, and costs little, since a hand and a trader are short. A rule as a function of the View and the list is what its test asks of it, and keeps the bot holding nothing between Choices. The Dark adds its damage to every hit, so the move that would hurt most there is the one with the most hits as well as the most damage, which a careful beginner would see. A record written before its line means every line in `runs.txt` has a record to replay, and a summary from an earlier batch would say a crashed batch was done.

## 2026-11-27: Balancing by the numbers, with the bot's batches

From Chapter 27's contract, `docs/BALANCE.md`: every number comes from the bot's batches over fixed seeds, the base batch of the first 10,000 for the targets, and the first 2,000 for judging a card or a find. `runner numbers` counts a finished batch's numbers into its `numbers.txt` by replaying each record, refusing a batch whose records don't replay with the data it's given. `runner compare` judges two batches over the same seeds by the seeds only one of them won, a difference meaning something when its square is at least 4 times their number, and not at all on fewer than 1,000 seeds. A card is judged by always taking it against never taking it; a find by runs that start with it, on a copy of the data whose tuning gives `startingFinds`, new in `rules::RunTuning`, which `rules::newRun()` starts the hero with. `runner batch --stall` holds the bot's attacks back while the hero is hurt, for the question of whether stalling pays. Changes are tried on copies of the data and the Release runner, outside the project, each a proposal to the owner with its numbers before and after; the golden records, the golden batch and the browser's run are made again after each, in a commit of their own.

**Why:** the bot's own picks measure its rules, so a card is judged by what taking it does, seed for seed; pairing by seed leaves only the seeds that went differently, which whole numbers can test, the same on every build. A find in the tuning is in the fingerprint, so a run that started with one is a record that replays with its data, where a batch's option would make records no runner could replay. A copy of the runner can't be changed by a build while its batches play, and the game's data changes only as the owner decides. Stalling needs a player that stalls, and handing the bot fewer Choices makes one without changing its rules.

## 2026-11-27: How the balance was built: numbers counted as a run is replayed, a shared runs.txt reader, and stalling in the runner

Chapter 27's builder, to `docs/BALANCE.md`. `runner numbers` is `src/runner/Numbers.cpp`; what it counts, run by run, is `runner::Tally`, in `src/runner/Tally.h`, which replays each record in the run's front and counts each choice before it's made, a turn's passed cards by the fight's `allowed()` just before, and each event it brings about, and `src/runner/TallyLines.cpp` writes the lines. It takes away any `numbers.txt` before it reads anything, so every refusal leaves none, and it says why a record doesn't replay: not there, not a run's, another version, other data, another seed, a choice refused, or another hash. `runner compare` is `src/runner/Compare.cpp`, and both read `runs.txt` through `src/runner/RunsFile.h`, which refuses a line that isn't a run's. `--stall` is the runner's, in `src/runner/BotRun.cpp`, which hands the bot the fight's legal Choices without the Attack plays while the hero is hurt, as far as `runner::STALL_TURNS`, 30. The content loader reads `startingFinds` with the same list and id checks as `startingDeck`, and the fingerprint adds them only when there are some, so the golden records keep their hashes.

**Why:** counting from the replayed front is what the contract asks, and the same front the game plays; counting each choice before it's made sees the hand and the offers as the bot saw them. Taking the old `numbers.txt` away first means no error path can forget to. One reader of `runs.txt` keeps the two commands from disagreeing on what a run's line is. Stalling is a way of handing the bot its Choices, not a rule of its own, so it belongs to the runner, and the bot, a contract, is unchanged.

## 2026-11-27: Round 1's three changes: the bot takes Gear, the cold, and a harder Heavy Hammer

The owner's decisions on `docs/balance/round-1.md`. The bot's lean rule takes a Gear card whenever one is offered, after any card its leanings take and never one they never take, as `docs/BOT.md` says. From turn 30 of a fight, `rules::COLD_TURN` in `src/rules/View.h`, as each of the hero's turns starts, after the lamp burns down, the cold takes `rules::coldLoss()` of the turn, 1 on turn 30 and 1 more each turn after, as a Damaged event at the hero whose one part is the new Cold part, which Guard doesn't stop, and a find with SurviveOnce can; so `RULES_VERSION` is 4. The lamp's tip, on the card table and in `runner show`, says when the cold comes and what it takes next, the log names it "The cold", and it plays the hurt cue. The Heavy Hammer deals 14, in the data and the design.

**Why:** the bot's own picks never took a Gear card, so the numbers judged the bot; taking every one offered won 383 of the judging seeds against 192. Some fights never ended, with the Seep Flask or with Guard enough on both sides, and a rule for long fights, not a change to one find, ends them all at a cost of about a run in 2,000. Always taking the Heavy Hammer won fewer runs than never taking it, at 11 and at 13 damage, and the same at 14. The Gear comes after the leanings' own take, so a balance batch's `--take <card>` still takes its card whenever it's offered, as the contract's case of leaning holds it to.

## 2026-11-27: Round 2's four changes: three cards and the mended Hammer

The owner's decisions on `docs/balance/round-2.md`. In `data/cards.json`, Lantern Swing deals 5, not 4, Single Jack 4 twice, not 3, and Gaff Hook 12, not 8, its Bleed still 3; and the mended Heavy Hammer 18, not 15. Measured again, the base batch won 2,118 of the first 10,000 seeds, 21.2%, and every target is met; Single Jack is `same` always taken, and Lantern Swing and Gaff Hook, `same` in their trials alone, are `worse` again with the others changed, as the round's last section says.

**Why:** each of the three lost runs, always taken, against the bot's own picks, and its trial alone, on a copy of the data, made it the same. The Hammer rose from 11 to 14 in Round 1, which left its mended form only 1 better, and 18 keeps the 4 it had.

## 2026-11-27: A mended card is better than its plain one

The owner's decision after Round 2: Single Jack+ deals 5 twice, not 4, Gaff Hook+ 15 and 4 Bleed, not 11, and Lantern Swing+ 6 and 2 Light, not 5, in `data/cards.json`. Our own test, `tests/engine/MendedTests.cpp`, holds every mended card to being better than the card it's mended from: it costs no more, is used up only if the plain one is and kept if it is, its effects, each trigger's at the same moment and its perks are the plain one's, each with a whole amount, its amount times its times, or a perk's amount, no less, and it's more in at least one of them.

**Why:** mending is what a camp's choice buys, so a mended card no better than its plain one wastes it, and Round 2's changes to the plain cards had left three so. A test holds every pair to it, so a change to a plain card that catches up with its mended form fails at once.

## 2026-11-28: An enemy's panel holds what's true now, and its next move is on a plate under it

From John's seventh playtest, on the card table, as `src/screen/table/README.md` says. An enemy's panel holds only what's true of it now, as the caver's does: its name, "X / Y health", "Guard N", dimmed at 0, on a row of its own, and its statuses, each a swatch and its name and points, as in "Bleed 3". What it will do next is under the panel, on a darker plate edged in chalk dashes, captioned "Next move", with a tail toward the figure, as a speech bubble has, and says its kind in words, as in "Attack 6", with no icon. The figure's place starts at the same height whatever the panel holds. An enemy rises where it stands as it makes its move, and leans toward the caver only as its blow crosses the table. The enemy a card that needs a target is aimed at, where the pointer is or the card is dragged, is lit all round in the lamp's color, and washed with it.

**Why:** John read the Guard on an enemy's Next plate as its Guard now, twice, and misjudged the Last Lamplighter, since the plate sat inside the same panel as the health, and the Guard now was a small shield and number beside the name. The first build kept the two apart, its next move in a captioned speech bubble and its health and Guard under the figure's feet, and read more plainly; there's no room under the pilot's figures, above its buttons, so its panel keeps the top, as the caver's does, and the bubble comes from the creature under it. Every enemy now has "Guard 0" where its Guard goes, so "Guard 10" on the plate can't be taken for it. A lean at the caver with every move made a Guard look like a blow, and three claw marks beside "Attack" were a mark nobody had explained, where the word already said it.

## 2026-11-28: A mend shows the card and what it becomes, as the hand draws them

From John's eighth playtest, on the camp's mend and a discovery's, as `src/screen/run/README.md` says. Each card in the deck to mend from is drawn as the hand draws it, by the card table's `drawCard()`, with its painting, cost, name and text, and what it becomes beside it the same way, with an arrow between them; a card that can't be mended is drawn alone, veiled, with "Can't be mended" beside it. The deck picker lays such a page out in pairs, 12 a page, four across and three down, each card 140 by 152 units, rather than its 28 small cards. Only how the screens draw changed, so no record or batch did.

**Why:** John asked to see the actual card, not just its text. A mended form can differ only in its cost, as Carbide Lamp+ does, which the text alone never showed. Cards 140 units wide are the narrowest at which every card's painting stays, its text being at most four Tiny lines, and 12 a page keep the whole deck at the contract's first camp, 12 cards, on one page, as its case of a camp's mend reads the first page alone.

## 2026-11-28: Round 3's changes: the bot's draw, the Rock Mimic's Slam and eight cards

The owner's decisions on `docs/balance/round-3.md`. The bot counts a card to draw only while the draw pile holds one, or the discard pile holds one that doesn't draw, as `docs/BOT.md` says, in `cardToDraw()`. In `data/enemies.json`, the Rock Mimic's Slam deals 8, not 11. In `data/cards.json`, with each card's text, Shore Up gains 15 Guard, not 11, Double Jack deals 7 twice, not 6, Feather and Wedge applies 6 Bleed, not 5, Boulder Wall gains 20 Guard, not 15, Chisel Strike deals 4, not 3, its Bleed still 3, Clove Hitch gains 6 Guard, not 5, Aimed Blow deals 11, not 10, and Open the Seam applies 15 Bleed, not 12; Shore Up+ gains 19, Boulder Wall+ 25 and Open the Seam+ applies 19, so each mended form is still better. Chisel Strike's 4 is the design's too. Measured again, the base batch won 5,475 of the 20,000 seeds, 27.4%, as the trial said, every line of it the trial's, and every target the base batch measures is met. `RULES_VERSION` stays 4.

**Why:** four runs of the long job never ended, since the bot played a Trim the Wick that only drew back the other, and a person would end the turn. The Mimic's 11 was the upper caves' biggest blow by far, and John met it in his first fight; at 8 it's still the biggest. Each of the eight cards was `worse` always taken, against the bot's own picks, and the bot counts all of what each does, so their numbers judge the cards; at these numbers each was `same`, or Clove Hitch a little `better`, since 6 Guard is the smallest step from 5.

## 2026-11-28: The bot aims a card it plays for the Light or a draw at the enemy nearest death

The owner's OK, given in his brief for the evening's seams on 28 November 2026, and recorded here after Part 5's review, `docs/reviews/part5.md`, finding 12, asked for it: the bot's ready rule aims a card it plays for the Light or a draw at the enemy nearest death, or plays it with `NO_TARGET`, as it aims its other attacks, as "for the Light" and "for a draw" in `docs/BOT.md` say. It came in bd5f750, with the contract's hashes rewritten in the same commit, and `tests/engine/BotRulesTests.cpp` holds it. The same commit's Chapter 23 count, eight buttons on the title, is the Field Journal's button, which Chapter 28's contract asks for, so it's in step with the title's contract, and is left as it is.

**Why:** a card that needs a target, played for its Light or its draw, was aimed at the first enemy in the list, wherever that was, so its hit was wasted where the bot's hit rule would have put it on the enemy nearest death. The review found the change made without a record of the owner's approval, so the refreshed hash didn't show it was his.

## 2026-11-28: The bot counts what a card does to the Light all together

The owner's decision on Part 5's review, `docs/reviews/part5.md`, finding 9: the bot counts what a card does to the Light all together, the Light now with each ChangeLight that holds added and each SetLight that holds setting it, in the card's order, as "How It Counts" in `docs/BOT.md` now says, in `lightAfter()` in `src/bot/Count.h`. So a card that gains 1 Light and loses 1 doesn't raise it, and neither the ready rule's "for the Light" nor the light rule plays it. The runner's stop at 1,000 choices in a turn stays as the backstop. No card in the data has more than one effect on the Light, so every count of the game's cards is as it was, and no run changed: the golden batch and every golden record are as they were.

**Why:** with copied data, two copies of a skill that costs 0, gains 1 Light, loses 1 and draws a card took turns in the hand for ever, since the bot saw the gain alone, and the batch's stop ended the run before the cold could. `tests/engine/BotRulesTests.cpp` holds the review's small case, at Light 2 with one copy in the hand and the other alone in the discard pile, and a whole run on a copy of the data that starts with two of them, which ends, where before it was stopped as endless.

## 2026-11-28: A fight's record names the data it was played with

The owner's decision on Part 5's review, `docs/reviews/part5.md`, finding 3: a practice fight's record carries the data's fingerprint, as a run's does, on a `data` line after its `version` line, and the runner replays it only with the data it was made with, `--data` naming another folder. A fight's record with no `data` line was made before this, and is refused with a plain message before any choice is made, since nothing says what data it was made with. The game writes the line in every practice save and the dev screen's record so far. `tests/records/old` keeps the six data files as they were before Round 3, with a practice fight and run-22 played with them, which the runner check refuses with today's data and replays with their own, on Windows and in Node alike. `RULES_VERSION` stays 4: no fight plays differently, and a fight's record from before is told apart by having no `data` line, where raising the version would set aside every expedition saved now, and make run-22 and the browser's run again, for no change in play. The four golden fight records each gained their `data` line, and kept their hashes.

**Why:** both runners rebuilt a fight against the data loaded now, so a retune changed what an old record replayed, as Round 2's Gaff Hook did, or stopped it replaying, where a retune changed which later choices were legal, and nothing said so.

## 2026-11-28: The hand is a fan, as a hand of cards is held

From Chapter 28, on the card table, as `src/screen/table/README.md` says. The hand is fanned as the first build's was: its cards lie on an arc along the bottom, each turned as the arc turns where it rests, lower toward the ends, 146 units apart, or closer as the hand grows, so the ends are no more than 780 apart and a full hand fits between the piles. Every name shows whole in a hand of six, and its start in one of ten. The card the pointer is on rises out of the fan upright and whole, where the card picked up rises, and stays risen while the pointer is in its place in the fan. A press finds a card where it's drawn, turned or risen, for a mouse and a finger alike, and a card flying to or from the hand turns as it goes. The real canvas turned what it drew through the drawing layer's own header, until the owner moved the turning into the Canvas, as the next entry says. Only how the table draws changed, so no record or batch did.

**Why:** a fan is how a hand of cards is held, and the first build's showed it. Of its details, the plainer were kept: the cards stay the pilot's size, and the middle card stands where the flat hand's did, whole on the screen; the cards are as far apart as leaves a name of a turn's hand whole, where the first build's overlapped them and cut each name short; and the card picked up rises as high as before, so its words read as they did. Without a pointer, as on a phone, a card rests turned, so a touch must find the turned card, and a risen card keeps its place in the fan, or the pointer below it would drop it, and find it, and raise it again, frame after frame. `Canvas.h` is a shared header, and turning wasn't in it, so the drawing layer turns through a header of its own rather than changing the contract without the owner's OK; it's the owner's to say whether turning belongs in the Canvas, so that the recording canvas, and the tests, can see a card turned.

## 2026-11-28: Turning is the Canvas's own

The owner's decision on the fan's question, in his brief for the fan's seams: turning what's drawn is in the canvas every screen draws through, `Canvas.h`, as `turn()` and `unturn()`, with the contract's hashes rewritten, rather than in a header of the drawing layer's own, which is gone. The real canvas turns as before, and the recording canvas, in `tests/contracts/RecordingCanvas.h`, records with each call the turns it was drawn in, so the table's tests see a card at rest in the fan drawn turned, and a risen or picked-up one upright. From the same brief, a turned picture's edges are smoothed over a pixel of the window, as a turned box's were: the painting is drawn as a mesh, whole inside its rectangle shrunk by half a pixel, and its edges fading to nothing across the band around it. Only how a card is drawn changed, so no record or batch did.

**Why:** a contract the tests can't see past is one they can't check: with the turning outside the canvas, the recording canvas drew every card upright, and no test could tell a card drawn turned from one drawn upright. A painting fills its rectangle to its edges, so turned, SDL's rotated texture left a stair at each, where the boxes beside it, drawn as meshes, were already smooth.

## 2026-11-28: What's drawn on top takes the press

The owner's decision before John plays the fanned hand, as `src/screen/table/README.md` says: on the card table, what's drawn on top takes a press, a mouse's or a finger's. The hand is drawn over the buttons and the piles, so a card picked up, or risen under the pointer, near the fan's right end, where it covers part of Undo, takes a click there, as a click anywhere on it does, never pressing Undo, which isn't lit under it; Undo is pressed only where nothing is over it. A card can be picked up only where it's drawn, so one still flying into the hand is found only once it has landed in its place, and a press in the gap it's flying to finds nothing there, and finishes the playing out, as a press on nothing does. Only how the table takes a press changed, so no record or batch did.

**Why:** a click on the top strip of a card picked up at the fan's right end pressed Undo, beneath it, and took the last card back, and a press in the gap a drawn card was flying to picked it up before it was drawn there. With the fan, a card rises over Undo whenever the pointer is on it, as well as once it's picked up.
