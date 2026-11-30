# Wickdown: The Decisions

Each decision about how the game is built, with the date it was made and the reason for it. The map these decisions shape is in `docs/ARCHITECTURE.md`.

## 2026-11-10: Start again from main

The real game starts again from `main`. The prototype stays on the `prototype` branch, to be looked at, not built on.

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
