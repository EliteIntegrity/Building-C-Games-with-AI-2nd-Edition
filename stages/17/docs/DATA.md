# Wickdown: The Data Files

Every card, enemy and find in the game is in a JSON file in `data/`, along with the design's numbers that aren't cards, enemies or finds. The `content` part reads the files with `content::loadFolder()`, in `src/content/Load.h`, checks them against every rule here, and hands over either the catalog or a list of what's wrong. This is their format: every file, every field, every rule a loader checks, and the exact words of each problem. It's part of the contract, as the headers are: Chapter 8's, with what Chapters 11 and 12 added. So it changes only with the owner's OK.

The format mirrors the vocabulary in `src/rules`, so it can say everything the rules can do so far, and nothing more. When a chapter teaches the rules something new, such as Gear or a status, the vocabulary and this format grow together. A card that needs a new kind of effect is a change to both, never a clever entry in a data file.

## The Four Files

| File | What it holds |
|---|---|
| `cards.json` | Every card, as a list of cards |
| `enemies.json` | Every enemy, as a list of enemies |
| `tuning.json` | The design's numbers that aren't cards, enemies or finds, as one object |
| `finds.json` | Every find, as a list of finds, from Chapter 11 |

The order of the cards in `cards.json`, of the enemies in `enemies.json` and of the finds in `finds.json` means nothing, because the catalog keeps them by id.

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
| True or false | JSON's `true` or `false`. `"true"`, `1` and `null` aren't |
| An id | Text made of the lowercase letters `a` to `z`, the digits `0` to `9` and underscores, starting with a letter, such as `pick_swing`. It names a card, an enemy, a move, a chance or a find |

A field such as `kind` takes one of a fixed set of words. Each word is the rules' own name for it, in lowercase, with underscores between words, so `EffectKind::GainStamina` is `gain_stamina`, `Target::AllEnemies` is `all_enemies`, `Moment::LightChanged` is `light_changed`, and `When::HealthBelowHalf` is `health_below_half`. A field's own name is the rules' name for it, as in `usedUp` for `CardDef::usedUp`, except for an effect's `do`, which is its `kind`.

## cards.json

A list of cards. Each card is an object with these fields. The first seven are needed, and the last four may be left out:

| Field | What it is | What it may be |
|---|---|---|
| `id` | The card's id | An id that no other card has |
| `name` | Its name, as it's printed | Text |
| `kind` | Its `CardKind` | `attack`, `skill` or `gear` |
| `rarity` | Its `Rarity` | `starter`, `common`, `uncommon` or `rare` |
| `cost` | What it costs, in Stamina | A whole number from 0 to 999 |
| `text` | What it does, as it's printed | Text whose numbers match its effects, triggers and perks, as "A Card's or a Find's Text" says |
| `effects` | What it does as it's played, carried out in order | A list of effects, which may be empty |
| `usedUp` | Whether it's Used up: once played, it goes on the used-up pile, out of the deck for the rest of the fight | True or false, and false when it's left out. A `gear` card can't be used up, since it stays in play |
| `kept` | Whether it's Kept: it isn't discarded as the turn ends | True or false, and false when it's left out |
| `triggers` | For Gear: what it does at moments while it's in play | A list of triggers, which may be empty, and is when it's left out. Only a `gear` card has this field |
| `perks` | For Gear: the rules it changes while it's in play | A list of perks, which may be empty, and is when it's left out. Only a `gear` card has this field, and its perks' kinds may be `ignore_dark_damage`, `dark_hits_harder` or `see_intentions_in_dim` |

A `gear` card stays in play for the rest of the fight once it's played, after carrying out its effects, if it has any. So it has at least one trigger or perk, since one with neither would do nothing while it's there.

### Effects

An effect is an object, on a card, on an enemy's move or in a trigger, as `rules::Effect` is:

| Field | What it is | What it may be |
|---|---|---|
| `do` | Its `EffectKind`: what it does | `damage`, `guard`, `draw`, `gain_stamina`, `change_light`, `set_light`, `apply_status`, `add_card`, `heal` or `summon`. Needed |
| `amount` | How much | A whole number in the range its `do` gives, below. Needed |
| `times` | How many times it's carried out, each time on its own | A whole number from 1 to 999. It may be left out, for 1 |
| `target` | Its `Target`: who it's aimed at | Needed for `damage`, `guard`, `apply_status` and `heal`, and only for them. On a card: `chosen`, `self`, `all_enemies`, `random_enemy` or `hero`. On an enemy's move or in a trigger, the same but `chosen`, since neither has a chosen enemy, so its effect would land on no one |
| `status` | For `apply_status`: the `Status` it gives | `might`, `footing`, `bleed`, `shaken` or `exposed`. Needed for `apply_status`, and only for it |
| `card` | For `add_card`: the card it adds copies of | The id of a card in `cards.json`. Needed for `add_card`, and only for it |
| `pile` | For `add_card`: the `Pile` its cards go to | `hand` or `discard_pile`. Needed for `add_card`, and only for it |
| `enemy` | For `summon`, from Chapter 12: the enemy it calls | The id of an enemy in `enemies.json`, so an enemy may call more of itself. Needed for `summon`, and only for it |
| `condition` | Its `Condition`: when it's carried out | `always`, `in_dark`, `not_dark`, `light_at_least`, `light_at_most` or `light_is`. It may be left out, for `always` |
| `conditionAmount` | The Light its condition goes by | A whole number from 0 to 10. Needed for `light_at_least`, `light_at_most` and `light_is`, and only for them |

| `do` | What it does | Its `amount` |
|---|---|---|
| `damage` | Deals the amount in damage to the target | From 0 to 999 |
| `guard` | The target gains the amount in Guard | From 0 to 999 |
| `draw` | The hero draws the amount in cards | From 1 to 999 |
| `gain_stamina` | The hero gains the amount in Stamina | From 1 to 999 |
| `change_light` | The Light goes up by the amount, or down for an amount below 0 | From 1 to 10, or from -10 to -1 |
| `set_light` | The Light becomes the amount | From 0 to 10 |
| `apply_status` | The target gains the amount in points of the effect's `status` | From 1 to 999 |
| `add_card` | The amount in new copies of the effect's `card` go to the hero's `pile` | From 1 to 999 |
| `heal` | The target gains the amount in health, up to its most | From 1 to 999 |
| `summon` | The amount in new enemies, each the effect's `enemy`, join the fight at the right-hand end, while fewer than 5 are alive, as `src/rules/Fight.h` says | From 1 to 5 |

`draw`, `gain_stamina`, `change_light`, `set_light`, `add_card` and `summon` aren't aimed at anyone, so they take no `target`. The loader aims them at `self`, as `Effect.h` asks, so a card with only those needs no enemy to be played at. 10 is `MAX_LIGHT`, and 5 is `MOST_ENEMIES`, the most enemies that can be alive in a fight at once, both in `Effect.h`. A damage of 0, or Guard of 0, is allowed, since Might and Footing can add to it, but a draw, a gain of Stamina, a change of Light, a status, a card added, a heal or a call that could never do anything isn't, and nor is a call for more enemies than can ever be alive at once.

An effect's condition is checked as the effect starts, against the Light then, as `Effect.h` says: `in_dark` holds at Light 0, `not_dark` above it, `light_at_least` at its `conditionAmount` or more, `light_at_most` at its `conditionAmount` or less, and `light_is` at its `conditionAmount` only. So "Deal 5 damage, or 12 in the Dark" is a `damage` of 5 whose condition is `not_dark` and a `damage` of 12 whose condition is `in_dark`.

### Triggers

A trigger is an object, on a `gear` card, on an enemy or on a find, as `rules::Trigger` is. It says what its holder does at one of a fight's moments, and `src/rules/Fight.h` says just when each moment comes. Both fields are needed:

| Field | What it is | What it may be |
|---|---|---|
| `moment` | Its `Moment` | `fight_start`, `turn_start`, `turn_end`, `card_played`, `light_changed`, `hurt`, `enemy_died`, `fight_end` or `light_fell` |
| `effects` | What its holder does then, carried out in order, as its `self` | A list of at least one effect, aimed as a move's are, never at `chosen` |

`light_fell` comes just after `light_changed`, when the Light fell, and never when it rose. So the Glowstone, which acts when the Light drops to 3, is a trigger at `light_fell` whose `guard` has the condition `light_is` and a `conditionAmount` of 3.

`place_entered`, the rules' ninth moment, isn't a word a trigger may have yet. It comes when the hero arrives at a place on the map, which the rules can't do until Chapter 16.

### Perks

A perk is an object, on a `gear` card or on a find, as `rules::Perk` is. It changes a rule for as long as the hero has it:

| Field | What it is | What it may be |
|---|---|---|
| `kind` | Its `PerkKind` | `ignore_dark_damage`, `dark_hits_harder`, `see_intentions_in_dim`, `map_sight` or `survive_once`, on a find. On a card, only the first three, since Gear can't break, and is gone before the map. Needed |
| `amount` | How much | A whole number from 1 to 999. Needed for `dark_hits_harder` and `map_sight`, and only for them |

`map_sight` does nothing in a fight. The Brass Compass has it, and the map it makes the lamplight reach further on arrives in Chapter 16.

### A Card's or a Find's Text

A card's text is written to read well, not made from its effects, so the loader checks that its numbers match them, and a number retuned in one place can't drift from the other. A find's text is checked the same way. The numbers in a text are its runs of digits, so `Deal 10 damage` has the number 10.

A card's or a find's numbers are the amount, the times and any `conditionAmount` of each of its effects and its triggers' effects, and the amount of each of its perks that has one. Amounts are without their signs.

- Every number in the text is 1, or one of its numbers. So `Lose 2 Light` can be a `change_light` of -2.
- Each amount, `conditionAmount` and perk's amount is a number in the text, unless it's 1, which a text often says in words, as in "draw a card". Times needn't be, since a text often says them in words, as in "twice".

So `Gain 1 Light, then draw a card` matches a `change_light` of 1 and a `draw` of 1, `Deal 2 damage 3 times` matches a `damage` of 2, carried out 3 times, and `Whenever the Light drops to 3, gain 5 Guard` matches a trigger whose `guard` of 5 has the condition `light_is` and a `conditionAmount` of 3.

## enemies.json

A list of enemies. Each enemy is an object with these fields. The first five are needed, and the last three may be left out:

| Field | What it is | What it may be |
|---|---|---|
| `id` | The enemy's id | An id that no other enemy has |
| `name` | Its name, as the player sees it | Text |
| `health` | Its health as a fight starts, or as it's called into one | A whole number from 1 to 999 |
| `moves` | Its moves | A list of at least one move |
| `pattern` | The ids of its moves and chances, in the order its turns go through them, starting again from the first after the last. As each turn starts, the one it has reached plans the enemy's move, unless a rule does | A list of at least one id, each the id of one of its moves or chances. An id may be there more than once, as in `["bite", "bite", "hunker"]` |
| `triggers` | What it does at moments, while it's alive, as its own `self` | A list of triggers, which may be empty, and is when it's left out |
| `chances` | From Chapter 12: the moves it picks among by chance, as "Chances" says | A list of chances, which may be empty, and is when it's left out |
| `rules` | From Chapter 12: the special moves it makes once each, as "Rules" says | A list of rules, which may be empty, and is when it's left out |

The Drip Bat's trigger is its frenzy: at `enemy_died`, an `apply_status` of 2 `might` aimed at `self`. The Tunnel Worm's pattern is `["strike", "burrow"]`, where `strike` is a chance between Crush and Lash, and the Swarm Mother's is `["brood", "brood", "call"]`, where `brood` is a chance between Sting and Shelter, and `call` a move whose `summon` calls two Drip Bats.

### Moves

A move is an object with these fields, all of them needed:

| Field | What it is | What it may be |
|---|---|---|
| `id` | The move's id | An id that none of its enemy's other moves has |
| `name` | Its name, as the player sees it | Text |
| `kind` | Its `MoveKind`, which is all the Dim shows of it | `attack`, `guard` or `trick` |
| `effects` | What it does, carried out in order by the enemy, which is its `self` | A list of effects, which may be empty |

The order of an enemy's moves matters, because a fight's `EnemyMoved` event names a move by its place in them.

A move's kind must be the one its effects make it, since in the Dim the kind is all the player sees of it, and in the Bright the number shown comes from the first damage of an attack, or the first Guard of a guard move. A move with a `damage` effect is an `attack`, whatever that effect's condition. One with a `guard` effect and no `damage` effect is a `guard` move. One with neither is a `trick`, as the Swarm Mother's call is.

### Chances

A chance, from Chapter 12, is an object with both of these fields, as `rules::ChanceDef` is. A pattern or a rule names it just as it names a move, and wherever it's named, the move is picked from the chance's picks as the enemy plans, from the fight's own random numbers, as `src/rules/Fight.h` says:

| Field | What it is | What it may be |
|---|---|---|
| `id` | The chance's id | An id that none of its enemy's moves and none of its other chances has. Another enemy's move or chance may have it |
| `picks` | The moves it picks among, in the order their weights are counted in | A list of at least two picks |

A pick is an object with both of these fields, as `rules::Pick` is:

| Field | What it is | What it may be |
|---|---|---|
| `move` | The move it picks | The id of one of its enemy's moves, and never a chance's |
| `weight` | How likely it is: its share of all its chance's weights | A whole number from 1 to 99 |

So the Tunnel Worm's `strike`, whose picks are Crush with a weight of 2 and Lash with 1, crushes twice as often as it lashes. A chance has at least two picks, since one with a single pick would always pick it, which is a move written the long way round, and so a mistake in the data. The same move may be in more than one pick.

### Rules

A rule, from Chapter 12, is an object with both of these fields, as `rules::RuleDef` is. As an enemy plans its move, the first of its rules that hasn't acted yet and whose `when` holds then acts: it makes the move instead of the pattern, and never acts again, as `src/rules/Fight.h` says:

| Field | What it is | What it may be |
|---|---|---|
| `when` | Its `When`: what must hold as the enemy plans | `health_below_half`, which holds when its health is less than half its most, rounded down, as every half is, so at 12 of 25 it doesn't, and at 11 it does; `alone`, when no other enemy is alive; or `in_dark`, when the Light is 0 |
| `move` | What it makes | The id of one of its enemy's moves, or of one of its chances, which then picks the move |

So "guard when below half health" is a rule whose `when` is `health_below_half` and whose `move` is a guard move. An enemy's rules are asked in their order.

## tuning.json

One object with these fields, both of them needed:

| Field | What it is | What it may be |
|---|---|---|
| `startingHealth` | The caver's health, and most health, as a run starts | A whole number from 1 to 999 |
| `startingDeck` | The deck a run starts with, in the order its shuffle starts from | A list of at least one id, each the id of a card in `cards.json`, and there once for each copy |

## finds.json

A list of finds. Each find is an object with these fields. The first three are needed, and the last two may be left out:

| Field | What it is | What it may be |
|---|---|---|
| `id` | The find's id | An id that no other find has. A card or an enemy may have it too |
| `name` | Its name, as it's printed | Text |
| `text` | What it does, as it's printed | Text whose numbers match its triggers and perks, as "A Card's or a Find's Text" says |
| `triggers` | What it does at moments, with the hero as its `self` | A list of triggers, which may be empty, and is when it's left out |
| `perks` | The rules it changes | A list of perks, which may be empty, and is when it's left out |

A find has at least one trigger or perk, since one with neither would never do anything.

## What the Loader Hands Over

`content::loadFolder()` reads the four files from a folder, and `content::loadText()` is handed their text instead, for tests. `loadText()` may be handed no `finds.json`, which is then a list of no finds, as Chapter 8's tests, from before there were finds, hand it. Both check everything here and hand over a `content::Content`. Neither throws: anything wrong is in the problems.

- When nothing is wrong, the catalog holds every card, enemy and find by id, the tuning holds `tuning.json`'s numbers, there are no problems, and the fingerprint is as below.
- When anything is wrong, the problems say what, the catalog and the tuning are empty, and the fingerprint is 0, so nothing half loaded can be played by mistake. A program shows every problem and stops.

### The Fingerprint

The fingerprint is `rules::fnv1a()`, from `Hash.h`, of a text that holds everything the loader loaded: every field of every card, effect, trigger, perk, enemy, move, chance, pick, rule and find in the catalog, and of the tuning. The text's layout is the code's to choose, as `describe()`'s is, so long as no two different loads can make the same text: a card named `Brace Up` with the text `Gain 4 Guard`, and one named `Brace` with the text `Up Gain 4 Guard`, must make different texts. So:

- The same data gives the same fingerprint, on every computer and in every build, from a folder or from text.
- It doesn't change with what isn't loaded: spaces and line breaks between JSON's parts, Windows' line ends, a byte order mark, the order of an object's fields, the order of the cards in `cards.json`, of the enemies in `enemies.json` or of the finds in `finds.json`, or a field written out with the value it has when it's left out: a `times` of 1, a `condition` of `always`, a `usedUp` or a `kept` of false, or `triggers`, `perks`, `chances` or `rules` of `[]`.
- It changes with everything that is: any id, name, text, word, number or true or false, and the order of a card's effects, triggers and perks, an enemy's moves, triggers, chances and rules, a move's or a trigger's effects, a chance's picks, a find's triggers and perks, a pattern and the starting deck.
- It's 0 when there are problems.

## Problems

A `content::Problem` names the file, the entry and what's wrong:

- **file** is `cards.json`, `enemies.json`, `tuning.json` or `finds.json`, whether the data came from a folder or from text.
- **entry** is the id of the card, enemy or find the problem is in. When the entry has no usable id, it's the entry's place in its file instead, counted from 1, after a `#`, as in `#3`. An id is usable when it's an id, as above, even if another entry has it too. **entry** is empty for a problem with a whole file, and for every problem in `tuning.json`, which has no entries.
- **what** is what's wrong, in exactly the words in "Every Problem" below. When the problem is in one of an entry's effects, moves, triggers, perks, chances, picks or rules, it starts with where: `effect 2: ` for a card's second effect; `move "bite": ` for the move with that id, or `move 2: ` for the second move, when its id isn't usable; `move "bite", effect 1: ` for a move's effect; `trigger 2: ` for an entry's second trigger, and `trigger 2, effect 1: ` for its first effect; `perk 1: ` for an entry's first perk; `chance "strike": ` for the chance with that id, or `chance 2: ` for the second chance, when its id isn't usable; `chance "strike", pick 1: ` for a chance's first pick; and `rule 2: ` for an enemy's second rule. Effects, moves, triggers, perks, chances, picks and rules are counted from 1, each in their own list.

### The Order

Problems come file by file: `cards.json`, then `enemies.json`, then `tuning.json`, then `finds.json`. In `cards.json`, `enemies.json` and `finds.json`, each entry's problems all come before the next entry's, in the file's order. Within an entry, and within `tuning.json`, the order is the code's.

The loader reports every problem it finds, not just the first. It leaves out only what it can't judge, so one mistake isn't reported over and over:

- When a file can't be read, isn't valid JSON, or isn't a list (or for `tuning.json`, an object), that's its only problem.
- When an effect's `do` is missing or isn't one of its words, its other fields aren't checked, not even for being there, since what they may be depends on it. A field that isn't an effect's still is. In the same way, when its `condition` isn't one of its words, its `conditionAmount` isn't checked, and when a perk's `kind` is missing or isn't one of its words, its `amount` isn't.
- When a card's `kind` is missing or isn't one of its words, its `triggers` and `perks` aren't checked, not even for being there or for being left out, and nor is whether it may be used up.
- A card's or a find's text is checked against its numbers only when the text and all its effects, triggers and perks are otherwise fine, and a move's kind only when the kind and all its effects are.
- A pattern's ids, and each rule's `move`, are checked only when its enemy's `moves` is a list and its `chances` is a list or is left out, and each pick's `move` only when `moves` is a list. The starting deck's and each `add_card` effect's `card` are checked only when `cards.json` is a list, and each `summon` effect's `enemy` only when `enemies.json` is a list, wherever the effect is. Each is checked against the ids as they're written in the moves, the chances, the cards or the enemies, when they're text, even in moves, chances, cards and enemies with problems of their own.
- Each id in a pattern or the starting deck that isn't one, and each number in a text that doesn't match, is reported once, however many times it's there.
- A find or a `gear` card is told it has no triggers and no perks only when each of them is left out or an empty list.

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
| `finds.json` isn't a list | `must be a list of finds, not <value>` |

**Any object.** These start with where, when they're in an effect, a move, a trigger, a perk, a chance, a pick or a rule.

| When | What |
|---|---|
| A card, an enemy or a find isn't an object. Its entry is its place, as in `#2` | `must be an object, not <value>` |
| An effect, a move, a trigger, a perk, a chance, a pick or a rule isn't an object | `must be an object, not <value>`, after where, as in `effect 2: must be an object, not 5` or `chance "strike", pick 2: must be an object, not 5` |
| A field that's needed isn't there | `"<field>" is missing` |
| A field isn't one of its object's | `"<field>" isn't a field of a card`, or of `an effect`, `an enemy`, `a move`, `a trigger`, `a perk`, `a find`, `a chance`, `a pick` or `a rule`, or `"<field>" isn't a field of tuning.json` |
| A card that isn't `gear` has `triggers` or `perks` | `"triggers" isn't a field of an attack card`, or `of a skill card`, and the same for `"perks"` |
| A `draw`, `gain_stamina`, `change_light`, `set_light` or `add_card` effect has a target | `"target" isn't a field of a <do> effect`, as in `"target" isn't a field of a draw effect`, with `an` for a word that starts with a vowel, as in `"target" isn't a field of an add_card effect` |
| An effect that isn't `apply_status` has a `status` | `"status" isn't a field of a <do> effect`, with `an` before a vowel, as before |
| An effect that isn't `add_card` has a `card` or a `pile` | `"card" isn't a field of a <do> effect`, and the same for `"pile"`, with `an` before a vowel, as in `"card" isn't a field of an apply_status effect` |
| An effect that isn't `summon` has an `enemy` | `"enemy" isn't a field of a <do> effect`, with `an` before a vowel, as in `"enemy" isn't a field of an add_card effect` |
| An effect whose condition is `always`, `in_dark` or `not_dark`, or left out, has a `conditionAmount` | `"conditionAmount" isn't a field of an effect whose condition is <condition>`, as in `... whose condition is in_dark`, or `... is always` for one left out |
| A perk that isn't `dark_hits_harder` or `map_sight` has an amount | `"amount" isn't a field of a <kind> perk`, with `an` before a vowel, as in `"amount" isn't a field of a survive_once perk` or `"amount" isn't a field of an ignore_dark_damage perk` |
| An object names a field more than once | `"<field>" appears twice in one object`, with no where, in the entry that holds it, or with an empty entry in `tuning.json`. The field's last value is the one checked and loaded, and nothing else goes unchecked for it |

**Values.** Each starts with where, when it's in an effect, a move, a trigger, a perk, a chance, a pick or a rule.

| Field | What |
|---|---|
| `id` | `"id" must be lowercase letters, digits and underscores, starting with a letter, not <value>` |
| `name`, `text` | `"name" must be some text, not <value>`, and the same for `"text"` |
| A card's `kind` | `"kind" must be attack, skill or gear, not <value>` |
| `rarity` | `"rarity" must be starter, common, uncommon or rare, not <value>` |
| `cost` | `"cost" must be a whole number from 0 to 999, not <value>` |
| `usedUp`, `kept` | `"usedUp" must be true or false, not <value>`, and the same for `"kept"` |
| `effects` | `"effects" must be a list of effects, not <value>`, or, for a trigger's empty list, `"effects" must have at least one effect` |
| `triggers` | `"triggers" must be a list of triggers, not <value>` |
| `perks` | `"perks" must be a list of perks, not <value>` |
| `do` | `"do" must be damage, guard, draw, gain_stamina, change_light, set_light, apply_status, add_card, heal or summon, not <value>` |
| An effect's `amount` | `"amount" must be a whole number from <least> to <most>, not <value>`, with the range its `do` gives, as in `from 0 to 999`, or `from 1 to 5` for `summon`. For `change_light`: `"amount" must be a whole number from 1 to 10 or from -10 to -1, not <value>` |
| `times` | `"times" must be a whole number from 1 to 999, not <value>` |
| A card's effect's `target` | `"target" must be chosen, self, all_enemies, random_enemy or hero, not <value>` |
| A move's or a trigger's effect's `target` | `"target" must be self, all_enemies, random_enemy or hero, not <value>` |
| `status` | `"status" must be might, footing, bleed, shaken or exposed, not <value>` |
| `card` | `"card" must be the id of a card in cards.json, not <value>` |
| `pile` | `"pile" must be hand or discard_pile, not <value>` |
| `enemy` | `"enemy" must be the id of an enemy in enemies.json, not <value>` |
| `condition` | `"condition" must be always, in_dark, not_dark, light_at_least, light_at_most or light_is, not <value>` |
| `conditionAmount` | `"conditionAmount" must be a whole number from 0 to 10, not <value>` |
| `moment` | `"moment" must be fight_start, turn_start, turn_end, card_played, light_changed, hurt, enemy_died, fight_end or light_fell, not <value>` |
| A card's perk's `kind` | `"kind" must be ignore_dark_damage, dark_hits_harder or see_intentions_in_dim, not <value>` |
| A find's perk's `kind` | `"kind" must be ignore_dark_damage, dark_hits_harder, see_intentions_in_dim, map_sight or survive_once, not <value>` |
| A perk's `amount` | `"amount" must be a whole number from 1 to 999, not <value>` |
| `health` | `"health" must be a whole number from 1 to 999, not <value>` |
| `moves` | `"moves" must be a list of moves, not <value>`, or, for an empty list, `"moves" must have at least one move` |
| A move's `kind` | `"kind" must be attack, guard or trick, not <value>` |
| `pattern` | `"pattern" must be a list of its moves' and chances' ids, not <value>`, or, for an empty list, `"pattern" must name at least one move or chance` |
| An id in a pattern | `"pattern" names <value>, which isn't one of its moves or chances` |
| `chances` | `"chances" must be a list of chances, not <value>` |
| `picks` | `"picks" must be a list of picks, not <value>`, or, for a list of fewer than two, `"picks" must have at least two picks` |
| A pick's `move` | `"move" must be the id of one of its moves, not <value>` |
| `weight` | `"weight" must be a whole number from 1 to 99, not <value>` |
| `rules` | `"rules" must be a list of rules, not <value>` |
| `when` | `"when" must be health_below_half, alone or in_dark, not <value>` |
| A rule's `move` | `"move" must be the id of one of its moves or chances, not <value>` |
| `startingHealth` | `"startingHealth" must be a whole number from 1 to 999, not <value>` |
| `startingDeck` | `"startingDeck" must be a list of card ids, not <value>`, or, for an empty list, `"startingDeck" must have at least one card` |
| An id in the starting deck | `"startingDeck" names <value>, which isn't a card in cards.json` |

**Across an entry.** Each starts with where, when it's about an effect, a move, a trigger or a perk.

| When | What |
|---|---|
| A card's usable id is an earlier card's | `an earlier card has the same id` |
| An enemy's usable id is an earlier enemy's | `an earlier enemy has the same id` |
| A find's usable id is an earlier find's | `an earlier find has the same id` |
| A move's usable id is an earlier move's of the same enemy | `an earlier move has the same id`, after where |
| A chance's usable id is the usable id of one of the same enemy's moves | `a move has the same id`, after where, as in `chance "bite": a move has the same id` |
| A chance's usable id is an earlier chance's of the same enemy | `an earlier chance has the same id`, after where |
| A `gear` card is used up | `it's gear, so "usedUp" must be false, not true` |
| A `gear` card has no triggers and no perks | `it's gear with no triggers and no perks, so it would do nothing in play` |
| A find has no triggers and no perks | `it has no triggers and no perks, so it would never do anything` |
| A number in a card's or a find's text is none of its numbers | `the text has the number <number>, which isn't the amount or the times of any of its effects`, with the number as it's written in the text, whether the entry's numbers are in its effects, its triggers or its perks |
| An effect's amount isn't in its card's or its find's text | `its amount, <amount>, isn't in the text`, after where, with the amount without its sign, as in `effect 1: its amount, 5, isn't in the text` or `trigger 1, effect 1: its amount, 5, isn't in the text` |
| An effect's `conditionAmount` isn't in the text | `its conditionAmount, <amount>, isn't in the text`, after where |
| A perk's amount isn't in the text | `its amount, <amount>, isn't in the text`, after where, as in `perk 1: its amount, 2, isn't in the text` |
| A move with a `damage` effect isn't an attack | `it has a damage effect, so "kind" must be attack, not <value>`, after where |
| A move with a `guard` effect and no `damage` effect isn't a guard move | `it has a guard effect and no damage effect, so "kind" must be guard, not <value>`, after where |
| A move with neither isn't a trick | `it has no damage or guard effect, so "kind" must be trick, not <value>`, after where |

## What the Format Can't Say Yet

Only what the rules can carry out. Discoveries, places and their outcomes, the `place_entered` moment, and anything else the later chapters bring all wait for the chapters that teach the rules them, and each one arrives in the vocabulary and in this format together, as chances, rules and calling did in Chapter 12. `map_sight` is the one perk the rules can't carry out yet: the Brass Compass needs it now, and the map it reaches further on arrives in Chapter 16.
