# Wickdown: The Data Files

Every card and enemy in the game is in a JSON file in `data/`, along with the design's numbers that aren't cards or enemies. The `content` part reads the files with `content::loadFolder()`, in `src/content/Load.h`, checks them against every rule here, and hands over either the catalog or a list of what's wrong. This is their format: every file, every field, every rule a loader checks, and the exact words of each problem. It's part of Chapter 8's contract, as the headers are, so it changes only with the owner's OK.

The format mirrors the vocabulary in `src/rules`, so it can say everything the rules can do so far, and nothing more. When a chapter teaches the rules something new, such as Gear or a status, the vocabulary and this format grow together. A card that needs a new kind of effect is a change to both, never a clever entry in a data file.

## The Three Files

| File | What it holds |
|---|---|
| `cards.json` | Every card, as a list of cards |
| `enemies.json` | Every enemy, as a list of enemies |
| `tuning.json` | The design's numbers that aren't cards or enemies, as one object |

The order of the cards in `cards.json`, and of the enemies in `enemies.json`, means nothing, because the catalog keeps them by id.

## Writing the Files

- Each file is JSON, as its standard, RFC 8259, has it, in UTF-8, with or without a byte order mark at the start. So there are no comments, and no comma after the last item of a list or an object.
- Spaces and line breaks between JSON's parts mean nothing, and nor does the order of an object's fields. Spaces inside text do.
- An object names each field once.
- No number in the data is more than 999, so the sums a fight makes stay well within the rules' whole numbers. Each field gives its own range.

These are the words used here for what a field may hold:

| Word | What it means |
|---|---|
| An object | A JSON object, in curly braces |
| A list | A JSON array, in square brackets |
| Text | A JSON string with at least one character in it |
| A whole number | A JSON number written without a fraction or an exponent, such as `5`, `0` or `-2`. `5.0`, `5e0` and `"5"` aren't whole numbers |
| An id | Text made of the lowercase letters `a` to `z`, the digits `0` to `9` and underscores, starting with a letter, such as `pick_swing`. It names a card, an enemy or a move |

A field such as `kind` takes one of a fixed set of words. Each word is the rules' own name for it, in lowercase, with underscores between words, so `EffectKind::GainStamina` is `gain_stamina`, and `Target::AllEnemies` is `all_enemies`.

## cards.json

A list of cards. Each card is an object with these fields, all of them needed:

| Field | What it is | What it may be |
|---|---|---|
| `id` | The card's id | An id that no other card has |
| `name` | Its name, as it's printed | Text |
| `kind` | Its `CardKind` | `attack` or `skill` |
| `rarity` | Its `Rarity` | `starter`, `common`, `uncommon` or `rare` |
| `cost` | What it costs, in Stamina | A whole number from 0 to 999 |
| `text` | What it does, as it's printed | Text whose numbers match its effects, as "A Card's Text" says |
| `effects` | What it does, carried out in order | A list of effects, which may be empty |

Gear, the vocabulary's third kind of card, stays in play for the rest of the fight, which the rules can't do until Chapter 11, so `gear` isn't a kind a card may have yet.

### Effects

An effect is an object, on a card or on an enemy's move, as `rules::Effect` is:

| Field | What it is | What it may be |
|---|---|---|
| `do` | Its `EffectKind`: what it does | `damage`, `guard`, `draw`, `gain_stamina`, `change_light` or `set_light`. Needed |
| `amount` | How much | A whole number in the range its `do` gives, below. Needed |
| `times` | How many times it's carried out, each time on its own | A whole number from 1 to 999. It may be left out, for 1 |
| `target` | Its `Target`: who it's aimed at | Needed for `damage` and `guard`, and only for them. On a card: `chosen`, `self`, `all_enemies`, `random_enemy` or `hero`. On an enemy's move, the same but `chosen`, since a move has no chosen enemy, so its effect would land on no one |

| `do` | What it does | Its `amount` |
|---|---|---|
| `damage` | Deals the amount in damage to the target | From 0 to 999 |
| `guard` | The target gains the amount in Guard | From 0 to 999 |
| `draw` | The hero draws the amount in cards | From 1 to 999 |
| `gain_stamina` | The hero gains the amount in Stamina | From 1 to 999 |
| `change_light` | The Light goes up by the amount, or down for an amount below 0 | From 1 to 10, or from -10 to -1 |
| `set_light` | The Light becomes the amount | From 0 to 10 |

`draw`, `gain_stamina`, `change_light` and `set_light` aren't aimed at anyone, so they take no `target`. The loader aims them at `self`, as `Effect.h` asks, so a card with only those needs no enemy to be played at. 10 is `MAX_LIGHT`, in `Effect.h`. A damage of 0, or Guard of 0, is allowed, since Might and Footing, from Chapter 11, can add to it, but a draw, a gain of Stamina or a change of Light that could never do anything isn't.

### A Card's Text

A card's text is written to read well, not made from its effects, so the loader checks that its numbers match them, and a number retuned in one place can't drift from the other. The numbers in a text are its runs of digits, so `Deal 10 damage` has the number 10.

- Every number in the text is 1, or the amount of one of its effects without the amount's sign, or the times of one of them. So `Lose 2 Light` can be a `change_light` of -2.
- The amount of each of its effects, without its sign, is a number in the text, unless it's 1, which a text often says in words, as in "draw a card".

So `Gain 1 Light, then draw a card` matches a `change_light` of 1 and a `draw` of 1, and `Deal 2 damage 3 times` matches a `damage` of 2, carried out 3 times.

## enemies.json

A list of enemies. Each enemy is an object with these fields, all of them needed:

| Field | What it is | What it may be |
|---|---|---|
| `id` | The enemy's id | An id that no other enemy has |
| `name` | Its name, as the player sees it | Text |
| `health` | Its health as a fight starts | A whole number from 1 to 999 |
| `moves` | Its moves | A list of at least one move |
| `pattern` | The ids of its moves in the order it makes them, one each enemies' turn, starting again from the first after the last | A list of at least one id, each the id of one of its moves. An id may be there more than once, as in `["bite", "bite", "hunker"]` |

### Moves

A move is an object with these fields, all of them needed:

| Field | What it is | What it may be |
|---|---|---|
| `id` | The move's id | An id that none of its enemy's other moves has |
| `name` | Its name, as the player sees it | Text |
| `kind` | Its `MoveKind`, which is all the Dim shows of it | `attack`, `guard` or `trick` |
| `effects` | What it does, carried out in order by the enemy, which is its `self` | A list of effects, which may be empty |

The order of an enemy's moves matters, because a fight's `EnemyMoved` event names a move by its place in them.

A move's kind must be the one its effects make it, since in the Dim the kind is all the player sees of it, and in the Bright the number shown is the first damage of an attack, or the first Guard of a guard move. A move with a `damage` effect is an `attack`. One with a `guard` effect and no `damage` effect is a `guard` move. One with neither is a `trick`.

## tuning.json

One object with these fields, both of them needed:

| Field | What it is | What it may be |
|---|---|---|
| `startingHealth` | The caver's health, and most health, as a run starts | A whole number from 1 to 999 |
| `startingDeck` | The deck a run starts with, in the order its shuffle starts from | A list of at least one id, each the id of a card in `cards.json`, and there once for each copy |

## What the Loader Hands Over

`content::loadFolder()` reads the three files from a folder, and `content::loadText()` is handed their text instead, for tests. Both check everything here and hand over a `content::Content`. Neither throws: anything wrong is in the problems.

- When nothing is wrong, the catalog holds every card and enemy by id, the tuning holds `tuning.json`'s numbers, there are no problems, and the fingerprint is as below.
- When anything is wrong, the problems say what, the catalog and the tuning are empty, and the fingerprint is 0, so nothing half loaded can be played by mistake. A program shows every problem and stops.

### The Fingerprint

The fingerprint is `rules::fnv1a()`, from `Hash.h`, of a text that holds everything the loader loaded: every field of every card, effect, enemy and move in the catalog, and of the tuning. The text's layout is the code's to choose, as `describe()`'s is, so long as no two different loads can make the same text: a card named `Brace Up` with the text `Gain 4 Guard`, and one named `Brace` with the text `Up Gain 4 Guard`, must make different texts. So:

- The same data gives the same fingerprint, on every computer and in every build, from a folder or from text.
- It doesn't change with what isn't loaded: spaces and line breaks between JSON's parts, Windows' line ends, a byte order mark, the order of an object's fields, the order of the cards in `cards.json` or of the enemies in `enemies.json`, or a `times` of 1 written out rather than left out.
- It changes with everything that is: any id, name, text, word or number, and the order of a card's effects, an enemy's moves, a move's effects, a pattern and the starting deck.
- It's 0 when there are problems.

## Problems

A `content::Problem` names the file, the entry and what's wrong:

- **file** is `cards.json`, `enemies.json` or `tuning.json`, whether the data came from a folder or from text.
- **entry** is the id of the card or enemy the problem is in. When the entry has no usable id, it's the entry's place in its file instead, counted from 1, after a `#`, as in `#3`. An id is usable when it's an id, as above, even if another entry has it too. **entry** is empty for a problem with a whole file, and for every problem in `tuning.json`, which has no entries.
- **what** is what's wrong, in exactly the words in "Every Problem" below. When the problem is in one of an entry's effects or moves, it starts with where: `effect 2: ` for a card's second effect; `move "bite": ` for the move with that id, or `move 2: ` for the second move, when its id isn't usable; and `move "bite", effect 1: ` for a move's effect. Effects and moves are counted from 1.

### The Order

Problems come file by file: `cards.json`, then `enemies.json`, then `tuning.json`. In `cards.json` and `enemies.json`, each entry's problems all come before the next entry's, in the file's order. Within an entry, and within `tuning.json`, the order is the code's.

The loader reports every problem it finds, not just the first. It leaves out only what it can't judge, so one mistake isn't reported over and over:

- When a file can't be read, isn't valid JSON, or isn't a list (or for `tuning.json`, an object), that's its only problem.
- When an effect's `do` is missing or isn't one of its words, its `amount`, `times` and `target` aren't checked, not even for being there, since what they may be depends on it. A field that isn't an effect's still is.
- A card's text is checked against its effects only when the text and all its effects are otherwise fine, and a move's kind only when the kind and all its effects are.
- A pattern's ids are checked only when its enemy's `moves` is a list, and the starting deck's only when `cards.json` is a list. Each is checked against the ids as they're written in the moves or the cards, when they're text, even in moves and cards with problems of their own.
- Each id in a pattern or the starting deck that isn't one, and each number in a card's text that doesn't match, is reported once, however many times it's there.

### Every Problem

In these words, `<field>` is a field's name, and `<value>` is the value that's wrong, as nlohmann/json's `dump()` writes it, so text keeps its double quotes, as in `"gear"`, and a number is as `dump()` writes it, as in `-1` or `1.5`, which can differ from the file: `1e2` is shown as `100.0`. A value that's a list is written `a list`, and one that's an object, `an object`.

**A whole file.** The entry is empty.

| When | What |
|---|---|
| A file isn't in the folder, or can't be read. Only `loadFolder()` reads files | `is missing, or can't be read` |
| It isn't valid JSON | `isn't valid JSON: reading stopped at line <line>`, where `<line>` is the line, counted from 1, that nlohmann/json's parser stopped at, as its parse error gives it |
| `cards.json` isn't a list | `must be a list of cards, not <value>` |
| `enemies.json` isn't a list | `must be a list of enemies, not <value>` |
| `tuning.json` isn't an object | `must be an object, not <value>` |

**Any object.** These start with where, when they're in an effect or a move.

| When | What |
|---|---|
| A card or an enemy isn't an object. Its entry is its place, as in `#2` | `must be an object, not <value>` |
| An effect or a move isn't an object | `must be an object, not <value>`, after where, as in `effect 2: must be an object, not 5` |
| A field that's needed isn't there | `"<field>" is missing` |
| A field isn't one of its object's | `"<field>" isn't a field of a card`, or of `an effect`, `an enemy` or `a move`, or `"<field>" isn't a field of tuning.json` |
| A `draw`, `gain_stamina`, `change_light` or `set_light` effect has a target | `"target" isn't a field of a <do> effect`, as in `"target" isn't a field of a draw effect` |
| An object names a field more than once | `"<field>" appears twice in one object`, with no where, in the entry that holds it, or with an empty entry in `tuning.json`. The field's last value is the one checked and loaded, and nothing else goes unchecked for it |

**Values.** Each starts with where, when it's in an effect or a move.

| Field | What |
|---|---|
| `id` | `"id" must be lowercase letters, digits and underscores, starting with a letter, not <value>` |
| `name`, `text` | `"name" must be some text, not <value>`, and the same for `"text"` |
| A card's `kind` | `"kind" must be attack or skill, not <value>` |
| `rarity` | `"rarity" must be starter, common, uncommon or rare, not <value>` |
| `cost` | `"cost" must be a whole number from 0 to 999, not <value>` |
| `effects` | `"effects" must be a list of effects, not <value>` |
| `do` | `"do" must be damage, guard, draw, gain_stamina, change_light or set_light, not <value>` |
| `amount` | `"amount" must be a whole number from <least> to <most>, not <value>`, with the range its `do` gives, as in `from 0 to 999`. For `change_light`: `"amount" must be a whole number from 1 to 10 or from -10 to -1, not <value>` |
| `times` | `"times" must be a whole number from 1 to 999, not <value>` |
| A card's effect's `target` | `"target" must be chosen, self, all_enemies, random_enemy or hero, not <value>` |
| A move's effect's `target` | `"target" must be self, all_enemies, random_enemy or hero, not <value>` |
| `health` | `"health" must be a whole number from 1 to 999, not <value>` |
| `moves` | `"moves" must be a list of moves, not <value>`, or, for an empty list, `"moves" must have at least one move` |
| A move's `kind` | `"kind" must be attack, guard or trick, not <value>` |
| `pattern` | `"pattern" must be a list of its moves' ids, not <value>`, or, for an empty list, `"pattern" must name at least one move` |
| An id in a pattern | `"pattern" names <value>, which isn't one of its moves` |
| `startingHealth` | `"startingHealth" must be a whole number from 1 to 999, not <value>` |
| `startingDeck` | `"startingDeck" must be a list of card ids, not <value>`, or, for an empty list, `"startingDeck" must have at least one card` |
| An id in the starting deck | `"startingDeck" names <value>, which isn't a card in cards.json` |

**Across an entry.** Each starts with where, when it's about an effect or a move.

| When | What |
|---|---|
| A card's usable id is an earlier card's | `an earlier card has the same id` |
| An enemy's usable id is an earlier enemy's | `an earlier enemy has the same id` |
| A move's usable id is an earlier move's of the same enemy | `an earlier move has the same id`, after where |
| A number in a card's text matches none of its effects | `the text has the number <number>, which isn't the amount or the times of any of its effects`, with the number as it's written in the text |
| An effect's amount isn't in its card's text | `its amount, <amount>, isn't in the text`, after where, with the amount without its sign, as in `effect 1: its amount, 5, isn't in the text` |
| A move with a `damage` effect isn't an attack | `it has a damage effect, so "kind" must be attack, not <value>`, after where |
| A move with a `guard` effect and no `damage` effect isn't a guard move | `it has a guard effect and no damage effect, so "kind" must be guard, not <value>`, after where |
| A move with neither isn't a trick | `it has no damage or guard effect, so "kind" must be trick, not <value>`, after where |

## What the Format Can't Say Yet

Only what the rules can carry out. Gear, the keywords Used up and Kept, statuses, conditions such as "in the Dark", the moments that Gear, finds and enemies hook into, perks, finds, discoveries, places and their outcomes, patterns that follow a rule, and the Drip Bats' frenzy all wait for the chapters that teach the rules them, and each one arrives in the vocabulary and in this format together.
