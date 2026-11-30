# Wickdown: Architecture

Approved by John on 10 November 2026. This is the shape only. Once it's approved, the next step writes the real headers and tests and compiles them. Chapter 4's architecture conversation arrives at this shape, and the book prints it.

## The Parts

| Part | Folder | What it does | May use |
|---|---|---|---|
| rules | `src/rules` | Everything about the game itself: fights, the lamp, statuses, the run, the map, random numbers and records | The C++ standard library only |
| content | `src/content` | Reads the JSON data into the rules' definitions, and reports what's wrong with it | rules, a JSON library |
| screen | `src/screen` | Draws the game, and turns clicks and touches into choices | rules, SDL3, SDL3_ttf |
| sound | `src/sound` | Plays sounds from the event log, and music that follows the Light | rules, SDL3, SDL3_mixer |
| platform | `src/platform` | Saving, file paths, and anything else that differs between Windows and the browser | SDL3 |
| game | `src/game` | The program itself: SDL3's callbacks, and wiring the parts together | all of the above |

Three more programs never open a window:

| Program | Folder | What it does | May use |
|---|---|---|---|
| tests | `tests` | The contracts' tests, using doctest | rules, content |
| runner | `tools/runner` | Replays a record, runs the bot, and runs batches for balancing | rules, content |
| checks | `tools/checks` | Rules turned into code: file sizes, forbidden includes and names, card text | The C++ standard library |

The arrows, in one place:

```
game    -> screen, sound, platform, content, rules
screen  -> rules
sound   -> rules
content -> rules
platform -> SDL3 only
rules   -> nothing
tests, runner -> content, rules
```

**Three rules about the arrows:**

1. **The rules depend on nothing.** They use no SDL, no files, no clock and no floating point. So the same rules run in the game, the tests, the runner and the browser, and give the same results.
2. **The screen and the sound only watch.** They read the game's state and its event log. They never change the game, and never talk to each other.
3. **There's one door in.** Every change goes through one `apply(Choice)`: `Fight::apply()` from Chapter 6, and `Run::apply()` from Chapter 16. The screen, the bot, the dev screen and a replay all use the same door, so a record of the choices is always complete.

CMake enforces the arrows. Each part is its own library, and a part can only include headers from the parts it links to. A check also scans the includes, in case someone adds a path by hand.

## The Rules, Inside

The key types (their names may change when the headers are written):

- **`Rng`:** random numbers. It uses `std::mt19937`, whose exact output the C++ standard fixes, so it's the same everywhere. It adds our own `range()` and `shuffle()`, because `std::uniform_int_distribution` and `std::shuffle` aren't fixed, and they differ between Visual Studio and the browser.
- **`Stream` and `streamSeed()`:** the five streams, each with its own seed made from the run's: the map, rewards, shuffles, fights and discoveries.
- **`Effect`:** one thing a card, a move or a find does. It has a kind, an amount, a number of times, a target, a status and a condition. It's a plain struct with enums, matching the JSON one to one.
- **`Trigger`:** a moment and the effects it sets off, for finds, Gear and some enemies.
- **`Perk`:** a short, fixed list of rule changes that aren't effects. An example is Canary Cage's "in the Dim, intentions still show in full". The code checks each one by name, so a new perk is a decision, not a quick fix.
- **`CardDef`, `EnemyDef`, `MoveDef`, `FindDef` and `DiscoveryDef`:** the definitions, as plain structs. An improved card is its own definition, with `+` on the end of its id.
- **`Catalog`:** every definition, by id, kept in `std::map`. It visits its entries in the same order everywhere, which `std::unordered_map` doesn't.
- **`Fight`:** one fight. Its state (the hero, the enemies, the piles, Stamina, Light and the turn) is one plain struct, read through `state()`, and `canApply()` and `apply()` are its only way in. It also has `visibility()` and `seenIntention()`, which say what the player may see, and `view()`, which gives the screen and the bot a `FightView` holding only that. The draw pile's order and whatever the lamp hides aren't in the View at all, so neither can peek, even by mistake (decision 9, proposed by Chapter 4's instance). The tests read the whole state.
- **`Event`:** one thing that happened, such as a card drawn, damage dealt or the Light changing. Every action adds events to the log, and the screen, the sound and the tests read them.
- **`Run`:** the whole run: the map, where you are, your health, deck, finds and silver, and the current fight or choice. `apply(Choice)` is the one door.
- **`Map`:** the levels, places and passages, made from the map stream.
- **`Choice` and `Record`:** a choice is one decision, such as "play card 2 on enemy 1", "end the turn" or "take passage 0". A record is the rules' version, the seed and every choice. Replays, saves and bug reports are all records. The dev screen's commands are choices too, so a bug found with them still replays.
- **`describe()` and `hash()`:** a text dump of a fight's whole state (and, from Chapter 16, a run's), and a 64-bit hash of that text. Tests compare hashes. When two machines disagree, comparing the dumps shows where.

**Rules about the rules:**

- **Whole numbers only.** A check fails if `float` or `double` appears in `src/rules`.
- **No `std::shuffle`, `std::uniform_int_distribution`, `std::random_device` or `std::unordered_map` in `src/rules`.** A check enforces this too.
- **The rules don't throw.** An action that isn't allowed is refused: it returns `false` and changes nothing.
- **New effect kinds, moments and perks are decisions,** recorded in `DECISIONS.md`, because the content depends on each one.

## The Data

The files in `data/` are `cards.json`, `enemies.json`, `finds.json` and `discoveries.json`. Ids are lowercase, with underscores. A card:

```json
{
  "id": "blind_swing",
  "name": "Blind Swing",
  "kind": "attack",
  "cost": 1,
  "rarity": "uncommon",
  "text": "Deal 5 damage, or 12 in the Dark.",
  "effects": [
    { "do": "damage", "amount": 5, "if": "not_dark" },
    { "do": "damage", "amount": 12, "if": "dark" }
  ],
  "improved": {
    "text": "Deal 7 damage, or 15 in the Dark.",
    "effects": [
      { "do": "damage", "amount": 7, "if": "not_dark" },
      { "do": "damage", "amount": 15, "if": "dark" }
    ]
  }
}
```

An enemy:

```json
{
  "id": "pale_crawler",
  "name": "Pale Crawler",
  "zone": "upper",
  "health": 24,
  "moves": [
    { "id": "bite", "name": "Bite", "kind": "attack",
      "effects": [ { "do": "damage", "amount": 6, "target": "hero" } ] },
    { "id": "hunker", "name": "Hunker", "kind": "guard",
      "effects": [ { "do": "guard", "amount": 8, "target": "self" } ] }
  ],
  "pattern": [ "bite", "bite", "hunker" ]
}
```

Two finds, one with a trigger and one with a perk:

```json
{
  "id": "spare_wick",
  "name": "Spare Wick",
  "text": "Start each fight with 2 more Light.",
  "triggers": [
    { "when": "fight_start",
      "effects": [ { "do": "change_light", "amount": 2 } ] }
  ]
}
```

```json
{
  "id": "canary_cage",
  "name": "Canary Cage",
  "text": "In the Dim, intentions still show in full.",
  "perks": [ "see_intentions_in_dim" ]
}
```

The content part loads the files into the `Catalog`. It refuses bad data with a list of what's wrong: an unknown effect, a missing or repeated id, or a pattern that names a move the enemy doesn't have. A check also compares each card's text with its effects, so the numbers on the card are always the numbers it plays.

## Records

A record is text, one choice to a line, so anyone can read one and paste it into a bug report:

```
record 1 seed 1234567
play 0 1
play 2 1
end
reward 1
path 2
```

The first line gives the format, the rules' version and the seed. The golden records in `records/` hold real runs. The tests replay each one and compare its final hash with the one stored beside it. When the rules change on purpose, the version goes up and the golden records are made again, as a decision. A save from an older version says so and starts a new run.

Saving adds each choice to the save as it's made, through the platform part, and loading replays the save.

## The Screen and the Sound

- **A fixed size.** The screen draws at 1280 by 720 with SDL3's logical presentation, which scales it to fit with bars at the edges.
- **Events become animations.** The rules finish an action at once, and the screen plays its events as animations, one after another. Input waits until they've finished, and a click speeds them up.
- **The Light sets the mood.** The screen's brightness follows it, and so do the music's layers. The sound plays from the same events as the screen.
- **Input becomes choices.** A click or a touch becomes a `Choice`, and the choice goes through the one door.

## The Platform and the Web

- **SDL3's main callbacks** (`SDL_AppInit`, `SDL_AppIterate`, `SDL_AppEvent` and `SDL_AppQuit`) instead of a loop, from the first skeleton. A browser won't run a loop that never returns.
- **One header, two implementations.** On Windows, saves go in SDL's preferences folder. In the browser, they go in the browser's own storage. The toolchain proof settles exactly how.
- **The web build** packs `data/` and `assets/` into the download. The tests and the runner also build for Node, so the replay suite runs on the browser's engine without opening a browser.

## Building

- **CMake, with presets:**
  - `windows-debug` and `windows-release`
  - `windows-asan`, with AddressSanitizer
  - `web-debug` and `web-release`
- **Warnings are errors:** `/W4 /WX` in Visual Studio, and `-Wall -Wextra -Werror` for the browser.
- **The libraries:** SDL3, SDL3_ttf, SDL3_mixer, nlohmann/json and doctest. The last two are one header each. SDL3_image isn't needed, because SDL 3.4 loads PNG files itself, and the art is PNG. They're all kept in the repository, so the build works offline, as FUNDAMENTALS' does.
- **One command runs everything:** `ctest --preset windows-debug` runs the tests, the golden replays and the checks.

## The Checks

These arrive in Chapter 13.

| Check | Catches |
|---|---|
| File size | A source file over 400 lines warns, and one over 600 fails |
| Line length | Code lines over 80 characters, so the book can print any file |
| Arrows | An include that breaks the dependency rules |
| Pure rules | Floating point, the forbidden standard library names, SDL or file access in `src/rules` |
| Content | Data the loader refuses, and card text whose numbers don't match its effects |
| Golden replays | A change that alters how a recorded run plays out |
| AddressSanitizer | Memory errors, under the `windows-asan` preset |

The checks are written in C++ and run through CTest, so readers don't need another language to run them.

## The Code Style

The series' style, as in the roguelike book:
- a plain-sentence comment before each type and function
- a comment on each standard include, saying what it's for
- PascalCase types, camelCase functions and variables, and a trailing underscore on private members
- braces on their own lines
- lines of 80 characters at most

Each part has its own namespace: `rules`, `content`, `screen`, `sound` and `platform`.

## Files for the Instances

- **`AGENTS.md`:** the standing orders. Codex reads it, and `CLAUDE.md` imports it, so both agents follow one set of rules.
- **`docs/ARCHITECTURE.md`:** this map, kept current by the instances.
- **`docs/DECISIONS.md`:** every decision, dated, and why it was made.
- **`docs/OWNERS.md`:** who owns each part, from Part 3 on.
- **`docs/HANDOFF.md`:** the note a fresh instance reads first. Your `Handoffs.md` is the model.
- **A README in each part's folder:** what the part does, and what it may use.

## Owners, from Part 3

| Part | Owner |
|---|---|
| rules, tests and checks | The lead instance (Claude). Header changes need John's yes |
| content data | The content instance (Claude) |
| screen | The table instance (Claude) |
| sound and music | John's Sound Engineer and Composer (Claude) |
| platform and the web build | The web instance (Claude), from Part 4 |
| art | Codex, from Claude's orders |
| reviews | Codex |

While instances work in parallel, the headers in `src/rules` are frozen.

## Left Out on Purpose

This is the right size for a game of about 10,000 lines. Each of these is something an AI suggests when it's asked for "professional architecture", and Chapter 4 explains why this game doesn't need it:

- **No class for each card or enemy.** Cards are data, and a small interpreter plays them. That avoids both the vibe-coded giant `switch` and an over-built hierarchy of 60 classes.
- **No entity-component system,** scripting language or plugin system.
- **No global managers or singletons.** Each part is handed what it needs.
- **No threads.** A deckbuilder doesn't need them, and the browser makes them awkward.
- **No exceptions** for the game's own logic.
- **No networking.**

## Where It Lands in the Book

| Chapter | The architecture gains |
|---|---|
| 4 | This shape, reached in conversation |
| 5 | The targets, the presets, the callbacks and the empty turn |
| 6 and 7 | `Rng`, `Effect`, `CardDef`, `Fight`, `Event`, and the first records |
| 8 | The content part and the data files |
| 11 | Triggers and perks |
| 13 | The checks |
| 14 | The dev screen's commands, as choices |
| 15 | `OWNERS.md` and the frozen headers |
| 16 | `Run`, `Map`, saving and loading |
| 23 to 25 | The platform part and the web build |

## The Contracts

John approved this shape on 10 November 2026 ("[...]"). The rules' real headers and the tests for Chapters 6 and 7 are drafted in `contracts/`, for his approval, with a README saying who writes what and how they were checked.

## Refined in Chapter 4

The game's own map, `game/docs/ARCHITECTURE.md`, came out of Chapter 4's conversation on 10 November 2026, and it's the map from then on. It keeps this shape and refines it:

- **More parts:** `bot` is a small library of its own, and the screen's drawing layer lives inside it as `screen/draw`, in the namespace `screen::draw`.
- **Different folders:** the programs are `src/game` and `src/runner`, rather than `tools/runner`. The contracts' tests live in `tests/contracts`.
- **The include check** is a CMake script run by CTest, from Chapter 5. The other checks still arrive in Chapter 13.
- **The catalog is readable.** The screen and the bot may read the catalog, since what's printed on a card is no secret. Only the fight beyond its View is off limits, so the View carries ids.
- **The rules' version** has two parts: a number raised when the engine changes, and a fingerprint of the numbers in the data files (from Chapter 8).
- **One tuning table,** `data/tuning.json`, for every number the design doesn't give, starting with the caver's 50 health.
- **The screen part arrives in Chapter 14.** Until then, the game program shows each fight in SDL's own debug text.
