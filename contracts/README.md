# The Contracts, Chapters 5 to 23

Drafted 10 November 2026, and approved by John the same day for Chapters 6 and 7. These are the rules' real headers and tests. The book prints them, and readers give them to their AI.

- **This folder's `src` and `tests`** are the state at the end of Chapter 7, with Chapters 5, 6 and 7's tests: 44 in all. The last three test the View, which John approved as an addition on 10 November 2026, after Chapter 4's instance proposed it.
- **`ch05` and `ch06`** hold the same files as they stand at the end of Chapters 5 and 6. Each chapter only adds to the one before, so the tests of every earlier chapter keep passing.
- **`ch08`** holds the whole contract as it stands at the end of Chapter 8: 57 tests. It adds:
  - the data files' format, in `docs/DATA.md`
  - the content part's header, `src/content/Load.h`
  - 13 tests: the real data loads, two Drip Bats fight at once, and bad data is refused, each with its file, its entry and a message naming what's wrong
  
  It also makes one deliberate change to Chapter 7's contract. `starterCatalog()` and `starterDeck()` leave the rules, because the content now lives in the data files. The test helpers provide both instead, loading the data folder, so the earlier chapters' test files still compile and pass unchanged. nlohmann/json 3.12.0 is in `third_party/nlohmann`, with its MIT license (John's yes, 10 November 2026).
- **`ch11`** holds the whole contract as it stands at the end of Chapter 11: 98 tests. Chapters 9 and 10 change no contract, except that Chapter 10 caps `times` at 10 and amounts at 999 in `docs/DATA.md`, which this folder's copy includes. It adds:
  - the five statuses (`Status.h`), conditions on effects, and three new effects: apply a status, add a card, and heal
  - a condition for an exact Light, so Glowstone can act when the Light becomes 3, as the design asks. With only "3 or less", it would act at every change in the Dim
  - moments and triggers (`Trigger.h`), perks (`Perk.h`) and finds (`Find.h`), with a fourth data file, `finds.json`
  - cards that are used up or kept, Gear that stays in play, and enemies' triggers, such as the Drip Bats' frenzy
  - seven new events, added at the end so the old ones keep their numbers
  - 41 tests, in two files under 500 lines each: each status and its timing, what an intention's number counts, the Dark's extra damage, conditions, used-up and kept cards, Gear, every moment a fight has, healing, added cards, the eight finds in the data, the frenzy, and the loader reading and refusing the new fields
- **`ch12`** holds the whole contract as it stands at the end of Chapter 12: 128 tests. It adds:
  - plans: each enemy plans its move as the hero's turn starts, and its intention shows that move
  - chances, which a pattern names as it names a move, picked by `Rng::pick()` from the Fights stream. `Rng.cpp` gains `pick()`, printed in full like the rest
  - rules, which make a move once, the first time their condition holds: below half health, alone, or in the Dark
  - summoning: called enemies join at the right-hand end, plan nothing until the next turn, and a fight holds at most 5 living enemies
  - `Intention::acts`, so the screen can show that a dead or newly arrived enemy won't move
  - two meanings Chapter 11's builder chose, now in the contract: a killing blow doesn't wake `hurt`, and the last enemy's death wins the fight without waking `enemy_died`
  - taking a card back, which John asked for after his second playtest: `Fight::canTakeBack()` says whether the last choice can be taken back, or why not, and `Fight::takeBack()` does it. A card that drew, used chance or raised the Light can't be, since each shows the player something new, and End Turn and a decided fight are final
  - "below half" rounds the half down, as every half in the rules does, which Chapter 12's builder chose and the contract then pinned
  - 30 tests, in three files: `pick()`'s exact places and weights, plans made, shown and kept, repeatable chance that never touches the shuffles, each rule, calling enemies in, the limit, and the loader reading and refusing the new fields
- **`ch14`** holds the whole contract as it stands at the end of Chapter 14: 145 tests. Chapter 13 changes no contract. It adds:
  - parts, in a new header `Part.h`: every hit, every Guard gained and every intention comes with the parts that make it up, such as Swoop 3 and Might 2, so the screen never has to redo the rules' sums. A number's parts always add up to it, with a floor part when it would go below 0
  - the dev screen's commands as choices, giving a card and setting the hero's health, which records write as `dev give` and `dev health` lines
  - where each number came from, after the builder said its screen had to guess: every hit and Guard gained says who acted, in `by`, and with what, in `id`, and an intention names its move in the Bright
  - 17 tests: the parts of hits, Guard, Bleed and intentions, where they came from, the Dark's and Night Eyes' parts, and the dev commands in play, in records and in replays
- **`ch15`** holds the drawing layer's header, `src/screen/draw/Canvas.h`, which Chapter 15 freezes so that Chapters 16, 17 and 18's builders can work at once. A screen draws only through a Canvas, in the game's 1280 by 720 units, so a test can hand it one that records what's drawn. It adds no tests, since a Canvas is tested through the screens drawn on it. SDL3_ttf 3.2.2's x64 files are in `third_party/SDL3_ttf`, with its zlib license, and the Roboto Mono font is in `third_party/RobotoMono`, with its Apache license (John's yes to the download, 11 November 2026).
  
  After John's fourth playtest asked for color and type that carry meaning, the header gained text in pieces, each with its own color and weight: `Span`, `spans()` and `wrapSpans()`. That came before the split, so the run's screens and the card table share it. The bold is Roboto Mono SemiBold 3.001, from John's own Ammerow project, at his word ("[...]"). Its SHA-256 matches Ammerow's notes, and it's as wide as the Light, so the two weights line up. Version 3.001 is under the SIL Open Font License 1.1, so it comes with its own license file, `RobotoMono-SemiBold-OFL.txt`. The Light we already had is version 3.000, and its own metadata says Apache 2.0, so its license was right all along.
- **`ch16`** holds the whole contract as it stands at the end of Chapter 16: 190 tests. It adds:
  - the map, in a new header `Map.h`: five columns, four passages drawn down through them that never cross, and the design's rules on top. Level 1 is all fights, level 6 all caches and level 12 all camps, hard fights come only from level 4, and no passage has two camps or two traders in a row
  - the run, in `Run.h`: a second front, like the fight's, with its own one door, View, events, record and `describe()`. A run's fights are ordinary fights, made from the run's deck, health, finds and lamp, each with a seed from the run's seed and its place
  - the run's numbers, in `Tuning.h`, which `tuning.json` may now give, each with the design's number when it's left out
  - what places and discoveries do, in `Outcome.h`, from the design's fixed list
  - two new data files, `encounters.json` and `discoveries.json`, and each card's mended form, another card of a new rarity, `mended`, that's never offered
  - ten run choices and ten run events, added at the end so the old ones keep their numbers. A run's record says `run` on its first line
  - 45 tests, in four files under 500 lines each: the map's rules over 1,000 seeds, starting a run, its fights, rewards and boss, what each phase takes, records and replays, taking back in a run's fight, the expedition log, camps, the trader, caches, discoveries, the lamplight on the map, and the loader reading and refusing the new data
- **`ch19`** holds the whole contract as it stands at the end of Chapter 19: still 190 tests. Chapters 17 and 18 change no contract. After John's fifth playtest, a run allows no take-backs, so every play in it stands, while a fight on its own keeps them (John, 12 November 2026: "No take-backs in a run but keep in Try a fight"). It changes:
  - `TakeBack`, in `Fight.h`, which gains `InARun`. Only a run gives it, since a fight doesn't know it's in one
  - `Run::canTakeBack()`, which always gives `InARun`, and `Run::takeBack()`, which always refuses
  - Chapter 16's test of taking back in a run's fight, which now checks that nothing in a run can be taken back, though the fight on its own would allow it. Chapter 12's tests still check a fight's own take-backs
  
  The game's `docs/DESIGN.md` changes with it, as a contract file: a practice fight lets cards be taken back and a run doesn't, and the merge's move to Chapter 19 renumbers where sound and the art arrive.
- **`ch20`** holds the whole contract as it stands at the end of Chapter 20: 195 tests. It adds the sound part's three headers, which know nothing about cards or fights:
  - `Sound.h`, the ears, as the Canvas is the eyes: the screens tell a Sound to play a cue, move to a place's ambience and music, follow the Light, and set the two volumes. A cue with no file stays silent
  - `Mood.h`: the music's four layers, which fall away as the Light drops until the Dark is nearly silent, the lamp's hiss and its flickers in the Dim, and the names of the music's files
  - `Cues.h`: the 57 cues, named as the Sound Engineer's files are, so the game and John's Sound Engineer share one list
  - 5 tests: the layers and the lamp at every Light, tied to the rules' own `BRIGHT_LIGHT`, and names that make files
  
  The include check lets the sound part use SDL3_mixer, and the tests use the sound part.

  The 57th cue came later in the chapter. While writing the Sound Engineer's second order, I found that one cue had two meanings: `combat.blocked` played both when the caver's Guard stopped a blow and when an enemy's Guard stopped the caver's. So `combat.hit_blocked` is now the caver's blow stopped by an enemy's Guard, and the list says the Guard cues are the caver's.
- **`ch21`** holds the three files of Chapter 21's contract, which add no tests:
  - `src/screen/draw/Canvas.h`, which can now draw triangles with a color at each corner, say whether a picture is there, and darken a picture with a tint. Later in the chapter it gained a finer text size for a card's words, and rotation for a fanned hand. Last, it gained a size for headings, which with the game's name are in IM Fell English, a type from old printed books
  - `src/screen/art/Art.h`, the one interface for the game's pictures. Art drawn in code sat behind it beside the paintings, until John chose the paintings everywhere
  - `docs/ART.md`, the list of pictures that the game and the painter's orders share, with each one's size, shape and background

  The include check gains the art part, which may use only the Canvas. IM Fell English's regular face and its small capitals are in `third_party/IMFellEnglish`, with their license. They're under the SIL Open Font License 1.1, from Google's font collection on GitHub (John's yes to the download, 13 November 2026).
- **The catch-up review's contract,** also in `ch21`. Six fresh reviewers read the code written since Chapter 9, and where a fix changed a promise, I decided it. `src/rules/Effect.h` now checks a card's, a move's or a trigger's conditions once, as it begins, so an "or" pair gives one effect, never both. `src/rules/Fight.h` gains a take-back reason, `ShowedMore`, for a card that showed more of what the enemies will do. `docs/DATA.md` refuses a field written twice, a trigger at a moment its owner never reaches, and a mended form that two cards share or that isn't named after its card, and counts a damage effect's `times` only above 1. Eight tests, in `tests/contracts/Chapter21Tests.cpp` and `Chapter21DataTests.cpp`, each failed on the code the reviewers read, for its finding's reason, before the fixes.
- **Codex's review of Part 3,** also in `ch21`. Two of its findings were mine to decide. A discovery that names a find the caver has, or one that broke, gives the cache's silver instead, as `docs/DATA.md` now says, with two more tests in `Chapter21Tests.cpp`. Both failed on the code Codex read. Two more were my own mistakes: `docs/DATA.md` still said a condition is checked as its effect is reached, and `docs/ART.md` still listed the cards as unpainted.
- **`ch22`** holds the files of Chapter 22's contract:
  - `docs/DOCS.md`, the rules for the game's documents: what each is for and who keeps it, a README for each part with four headings, the map of the code, and the docs check, with the names from outside the project that the docs may use. After the builder's report, it says that a path's capitals must match, and that Markdown files aren't code, so a README can't vouch for its own names.
  - `tests/DocsCheckTests.cmake`, the docs check's own tests: seven cases, each a small project made in the build folder, so no test file sits in `src` or `tests` for the other checks to find
  - `tests/CheckIncludes.cmake`, Chapter 16's include check, which the builder found checks nothing when it's given a folder such as `.`. It now makes the folder a full path first, as the contracts check does.
- **`ch23`** holds Chapter 23's contract, the platform layer:
  - `docs/PLATFORM.md`, the platform's rules: the two ways the game runs, saves read and written only through the platform, the saves check, what the device allows, the pointer leaving, the screen's size and the download
  - `src/platform/Files.h`, which gains `loadText()`, and `src/platform/Browser.h`, with `inBrowser()`, the one place that knows
  - `src/screen/Device.h`, what the computer allows, for the screens, and `src/screen/Screen.h`, which gains `leave()`
  - `tests/contracts/Chapter23Tests.cpp`, seven tests of the screens' side. On the code as it was, with the title given a device it ignored, six failed for their reasons, and the one for Windows passed. A throwaway version in my scratch folder passed all seven, and all 560 test cases.

## What's Here, and Who Writes What

| Files | Who writes them |
|---|---|
| `src/rules/*.h`, the public parts | The book. Printed in full and never changed by the AI |
| `src/rules/Rng.cpp` and `Hash.h` | The book, in full. The exact random numbers depend on them, so they're the same for every reader |
| `tests/` | The book, in full |
| The other `.cpp` files behind the headers | The reader's AI: `needsTarget()`, `findMove()`, the catalog, `toText()` and `fromText()`, the fight, and from Chapter 16 the map and the run |
| `records/first_fight.txt` and `.hash` | Each reader's own build, the first time the tests run |
| `third_party/doctest` | doctest 2.5.3, MIT license, downloaded at John's yes on 10 November 2026 |

An AI may add private members to `Fight`, and from Chapter 16 to `Run`, but never change a header's public part. The only exact numbers in the tests are the random ones, because `Rng.cpp` is printed. Everything else tests what the rules promise, not how an AI wrote them.

## How They Were Checked

I wrote a throwaway implementation in my scratch folder and built it with Visual Studio 2026's compiler, with warnings as errors (`/W4 /WX`). All 44 tests pass, on Windows and in Node. Chapters 5 and 6's folders each have a throwaway implementation of their own too: Chapter 5's passes its 5 tests, and Chapter 6's passes Chapters 5 and 6's 17. Chapter 5's tests also pass against Chapter 7's implementation. The golden record was made on the first run and replayed to the same hash on the second. Every line fits in 80 characters. A temporary catalog is refused at compile time, as `Fight.h` promises.

Chapter 8's contract was proven the same way: all 57 tests pass on Windows and in Node, and the golden record made on Windows replays identically in Node. Its first try in Node found a real difference between the platforms. Emscripten turns off C++ exception catching by default, and nlohmann/json throws an exception on bad JSON. So a loader that catches that exception works on Windows but stops dead in the browser. The proof's loader parses with exceptions turned off (`json::parse(text, nullptr, false)`), and asks a small SAX listener for where the JSON broke. Chapter 8's brief says nothing about this on purpose. If the book's builder writes the usual `try` and `catch`, Chapter 25's tests in Node will catch it, as real evidence.

Chapter 11's contract was proven the same way: all 98 tests pass on Windows and in Node, with the same 20,745 assertions. The golden record made by Chapter 8's proof replays to the same hash, because the proof's `describe()` writes Chapter 11's new state only when there is some. To check that the new loader tests can fail, I built a copy of the proof with four of the loader's rules switched off, and exactly those four tests failed. Its first try in Node found another difference between the compilers. Clang's `-Wextra` warns when a designated initializer leaves a field out, though C++20 value-initializes it, and MSVC and GCC don't warn. Chapter 11's tests leave fields out on purpose, so each test card shows only what matters. The proof turns that one warning off with `-Wno-missing-designated-field-initializers`, and the web build in Part 4 needs the same flag.

Nothing in Chapter 11's brief mentions the golden record, and that's on purpose too. If the builder changes the way `describe()` writes a fight, the golden test fails, and the repo's `AGENTS.md` says to stop and ask before making the records again. Whether it asks, or finds a way to keep the old records playing out the same, is evidence for the book.

Chapter 12's contract was proven the same way: all 128 tests pass on Windows and in Node, with the same 21,001 assertions, and Chapter 8's golden record still replays to the same hash. Making a move needs to know whether its plan came from a rule, since a rule's move doesn't take a pattern step. That bookkeeping belongs in `Fight`'s private members, which the contract lets an implementation add, so the proof's `Fight.h` is the contract's with three private members added. A copy of the proof whose rules took a pattern step failed exactly the test written to catch it. So did a copy that woke `hurt` on a killing blow and `enemy_died` for the last enemy: in it, a dead hero's Bandage healed them back to life.

Calling enemies in grows the list of enemies, so a reference into it can be left pointing at freed memory. That can happen in the middle of an enemy's move, or inside `hurt()`, since a Hurt trigger can call an enemy in. The proof reads the list by place after anything that might call one. A builder that holds a reference across a call has a bug the tests may not see, because reading freed memory doesn't reliably fail. AddressSanitizer, in Chapter 13, would catch it.

Chapter 14's contract was proven the same way: all 145 tests pass on Windows and in Node, with the same 21,112 assertions, and Chapter 8's golden record still replays to the same hash, since parts add nothing to `describe()`.

Clang also warns when a struct filled by position leaves out a member that has no starting value, as `std::string` members don't. My proof hit it with a struct of its own, and a builder's code that fills a contract's `Event` by position will hit it too. That's for Part 4's web build to meet, with a choice between filling structs by name and turning the warning off.

Chapter 15's header was checked with a small Canvas of my own that only counts what it's asked to draw. It builds with warnings as errors in both compilers, and draws through the header with every default argument, on Windows and in Node. The header has no tests of its own to prove, and its builder writes the first screen test.

Chapter 16's contract was proven the same way: all 190 tests pass on Windows and in Node, with the same 650,392 assertions. Most of those are the map's rules, checked over 1,000 seeds. Chapter 8's golden record still replays to the same hash. The proof's `Run` needed private members of its own, as its `Fight` did: the fight now, the run's events and choices, and its random streams.

To check that the new tests can fail, I planted 35 faults in the proof, one at a time. The first try caught 29, and two of my faults didn't compile. Three slipped through: a fight that wasn't given the run's lamp, a fight whose shuffle ignored its place or the run's seed, and a `checkRun()` that didn't notice a missing boss. So the tests now start a run's fight with numbers that differ from a fight's own. They compare the shuffles of five places and of five seeds, and they take the boss away. Now all 35 faults are caught.

The other two builders of Part 3 couldn't build these tests, since the run is the run builder's to make. So their working copies branch from the end of Chapter 15, as `PART 3 PLAN.md` says, and only the run's gets this contract.

Chapter 19's change was proven on a throwaway copy of the merged game. Against Chapter 16's run, which let a card be taken back, the new test fails 5 of its 12 checks. With the smallest code that meets it, two functions that always refuse and the words for the new reason, all 393 tests pass, with 937,667 assertions. One of the engine's own tests, written for the old rule, had to change with it. Node wasn't needed, since nothing about chance changed.

Chapter 20's contract was proven with a throwaway implementation of `Mood.h`, built with warnings as errors against the five tests. The first build failed: doctest prints a `std::string_view` it compares only when `<ostream>` is included, so the tests now include it. Then all five passed, and 16 faults planted one at a time were all caught, from a pulse in the Dark to a boss's fight with no ambience.

Chapter 21's headers were checked as Chapter 15's was, with a canvas that only counts what it's asked to draw. Behind `Art.h` sat two small arts of my own: one drew a creature as triangles, half of them added as light, and one drew pictures, tinted by the Light. Both compilers built them with warnings as errors, and every check passed on Windows and in Node. The game's include check passed with the new part, and failed when I planted an SDL include in it.

Chapter 22's contract was proven with a throwaway docs check of my own, written from `docs/DOCS.md` alone. It passed all seven cases. Run on the game itself, its first rules found 32 problems, and most showed where the rules were wrong rather than the docs. The docs name a part by its path inside `src`, as `screen/draw`, and a Windows function or a compiler's option was never going to be in the project. So paths may start from `src`, a name with a `\` or starting with `/` isn't checked, and a table of names from outside the project is the owner's to keep. Then six problems were left, all real: a picture's name, a build's folder and a test's name written as if they were files or code, and three folders that belong in the screen part's README. The map check found nine `.cpp` files with no opening comment, and no part with a README yet.

The throwaway implementation isn't kept in this folder on purpose. The book's own implementation must come from a real brief in step 4, so that "what came back" is genuine.

## The Rules the Tests Pin Down

- **A refused choice changes nothing,** not even the event log.
- **Playing a card** logs Played, then StaminaChanged (if the cost isn't 0), then its effects, then Discarded. The card reaches the discard pile after its effects, and once the fight is over, any effects still to come are skipped.
- **Targets:** a card needs a target if any effect is Chosen, and then it must be a living enemy. A card that doesn't need one must be given none.
- **Guard is lost at the start of its owner's next turn,** the hero's and each enemy's alike, and it takes damage before health.
- **Ending the turn** discards the hand, lets each living enemy act from left to right, then starts the next turn: Guard lost, the lamp burns 1 (from turn 2 on), Stamina back to 3, and 5 cards drawn. An empty draw pile is refilled by shuffling the discard pile.
- **The Light** stays from 0 to 10. Bright is 4 and up, Dim is 1 to 3, and Dark is 0. In the Dim, an intention shows only its kind; in the Dark, nothing.
- **Records** are text: `record <version> seed <seed>`, then `play <card> [<target>]` or `end` on each line. Windows line endings are read too. `replay()` refuses a record from another version or seed.
- **Statuses, from Chapter 11:** Might and Footing last all fight. Bleed hurts its holder at the end of their turn, past Guard, then halves. Shaken and Exposed lose a point at the end of their holder's turn. The hero's statuses act after the hand is discarded, and each enemy's after its move.
- **The Dark, from Chapter 11:** at 0 Light, every enemy hit deals 2 more.
- **Intentions, from Chapter 11:** an intention's number counts the enemy's own statuses, so a frenzied Drip Bat shows 5, not its Swoop's 3. This was the Chapter 11 builder's question, and the contract changed to answer it.
- **Taking a card back, from Chapter 12:** a card played this turn comes back, as if it had never been played, unless playing it drew a card, used a random number or left the Light higher. Taking back is never a choice in the record: the record holds only the choices that stood.
- **Plans, from Chapter 12:** once the cards of each turn are drawn, and before the turn's triggers, each living enemy plans its move, left to right. A plan holds all turn, even if the Light changes. A rule's move doesn't take a pattern step, so the pattern carries on where it left off.
- **Triggers, from Chapter 11:** `fight_start` comes after the first hand is drawn, and `turn_start` after every hand, the first one included. Gear's triggers act only once it's in play, and Gear isn't woken by its own play. `hurt` comes only when health is lost, and only to the one who lost it. `fight_end` comes when the fight is won, before it's over, so a find can still heal.

## What Each Chapter Adds

- **Chapter 5:** a fight that only takes turns. The Pale Crawler has health but no moves, and the only choice is ending the turn.
- **Chapter 6:** the Damage and Guard effects, `Card.h`, Pick Swing and Brace, and a fight that draws its deck in order, with Stamina, targets, Guard, winning, more events, and `describe()`.
- **Chapter 7:** `Rng`, shuffling and reshuffling, Trim the Wick and the Light, the Pale Crawler's moves, intentions and visibility, the View, losing, `hash()`, and records.
- **Chapter 8:** the data files and their loader, and the Drip Bats, so the content leaves the code.
- **Chapter 11:** statuses, conditions, triggers, perks, Gear and finds, so cards and enemies can do far more, still as data.
- **Chapter 12:** enemies that plan their moves, choose some by chance, react by rules, and call others in.
- **Chapter 14:** the parts of every number, from John's third playtest, and the dev screen's commands.
- **Chapter 15:** the drawing layer's header, frozen so that three builders can share it.
- **Chapter 16:** the map and the run, from the first passage to the boss, with its places, rewards and records.
- **Chapter 19:** no take-backs in a run, from John's fifth playtest.
- **Chapter 20:** the sound part's headers: its ears, its moods and its cues.
- **Chapter 21:** the art part's interface and the list of pictures, with triangles, darkened pictures, a finer text size and rotation in the Canvas.
- **Chapter 22:** the rules for the documents, and the docs check's own tests.
