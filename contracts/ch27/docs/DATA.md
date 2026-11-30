# Wickdown: The Data Files

The game's content lives in six JSON files in `data/`. The content part reads them, checks every entry, and fills the rules' catalog. This document is a contract, like the rules' headers: the files must follow it, and the loader refuses anything that doesn't.

Every file is one JSON object. Ids are lowercase letters, digits and underscores, starting with a letter, such as `pick_swing`. A field the format doesn't name is refused, so a misspelled field is caught rather than ignored. So is a field that an entry has no use for, such as a `status` on a `damage` effect. A field written twice in one entry is refused too, since only one of its values could be kept.

## `cards.json`

```json
{
  "cards": [
    {
      "id": "pick_swing",
      "name": "Pick Swing",
      "kind": "attack",
      "rarity": "starter",
      "cost": 1,
      "text": "Deal 5 damage.",
      "effects": [ { "do": "damage", "amount": 5 } ]
    }
  ]
}
```

| Field | Holds |
|---|---|
| `id` | The card's id, unique among the cards |
| `name` | The name printed on it |
| `kind` | `attack`, `skill` or `gear` |
| `rarity` | `starter`, `common`, `uncommon` or `rare`, or `mended` for a card's mended form, which is never offered |
| `cost` | Its Stamina cost, from 0 |
| `text` | The words printed on it. Every number in them must be one of the card's numbers, as The Numbers in the Text explains |
| `effects` | What it does when it's played, in order: at least one effect. Gear may leave it out |
| `usedUp` | `true` if the card leaves the fight once it's played. Left out, it's `false` |
| `kept` | `true` if the card stays in the hand when a turn ends. Left out, it's `false` |
| `triggers` | Gear only: what it does at moments while it's in play |
| `perks` | Gear only: the rules it changes while it's in play |
| `mended` | The id of its mended form: another card, of rarity `mended`, that a camp turns it into. Its id is the card's own with `_mended` after it, as `pick_swing_mended` is, since it shows the card's picture, and no other card may name it. Left out, it can't be mended |

A Gear card goes into play when it's played, and stays there for the rest of the fight. It needs at least one trigger or perk, or it would do nothing there. Since it never reaches a pile, it can't be used up.

```json
{
  "id": "belay_rig",
  "name": "Belay Rig",
  "kind": "gear",
  "rarity": "uncommon",
  "cost": 2,
  "text": "At the start of each turn, gain 3 Guard.",
  "triggers": [
    { "when": "turn_start",
      "effects": [ { "do": "guard", "amount": 3 } ] }
  ]
}
```

## Effects

| Field | Holds |
|---|---|
| `do` | `damage`, `guard`, `draw`, `gain_stamina`, `change_light`, `set_light`, `apply_status`, `add_card`, `heal` or `summon` |
| `amount` | A whole number. For `change_light` it's -999 to 999 but not 0; for `set_light` it's 0 to 10; for the rest it's 1 to 999 |
| `times` | How many times a `damage` effect hits: 1 to 10, and 1 if it's left out |
| `target` | `chosen`, `all_enemies`, `random_enemy`, `self` or `hero` |
| `status` | The status that `apply_status` adds points of: `might`, `footing`, `bleed`, `shaken` or `exposed` |
| `card` | The id of the card that `add_card` adds, which must be in `cards.json` |
| `to` | Where `add_card` puts the new card: `hand` or `discard`, and `hand` if it's left out |
| `enemy` | The id of the enemy that `summon` calls, which must be in `enemies.json` |
| `if` | A condition: `dark`, `not_dark`, `light_at_least`, `light_at_most` or `light_is`. The effect happens only while it holds |
| `light` | The Light that `light_at_least`, `light_at_most` and `light_is` compare with, from 0 to 10 |

For `apply_status`, the amount is the points it adds. For `add_card`, it's the number of copies. For `heal`, it's the health given back, which never goes above full. For `summon`, it's how many of the enemy to call.

Only `damage` has `times`, and only `apply_status` has `status`. Only `add_card` has `card` and `to`, and only `summon` has `enemy`. The three Light conditions must have `light`, and nothing else may.

A card's conditions are all checked as it's played, a move's as it's made and a trigger's as it wakes, before any of their effects happen. So one card can deal 5 damage, or 12 in the Dark, and never both, even when its first hit sets off something that changes the Light:

```json
"effects": [
  { "do": "damage", "amount": 5, "if": "not_dark" },
  { "do": "damage", "amount": 12, "if": "dark" }
]
```

When `target` is left out, a card's `damage` and `apply_status` go to the `chosen` enemy, and an enemy's move sends them to the `hero`. Every other effect goes to `self`. A card can't target the `hero`, since a card's `self` is the hero, and an enemy's move can't target the `chosen` enemy, since nobody chooses for it. Triggers differ a little, as their section explains.

Five effects always act on the hero and the lamp, whatever their target. Those are `draw`, `gain_stamina` and `add_card`, and the two that change the Light. A summon always calls its enemies to the right-hand end, whatever its target, and only an enemy's move or trigger can summon.

## Statuses

| Status | What it does |
|---|---|
| `might` | Each hit its holder deals does 1 more for each point, all fight |
| `footing` | Each Guard its holder gains is 1 more for each point, all fight |
| `bleed` | At the end of its holder's turn, the holder loses that much health, past any Guard. Then the points halve, rounding down |
| `shaken` | Each hit its holder deals does 2 less. The points are turns, and drop by 1 at the end of its holder's turn |
| `exposed` | Each hit its holder takes does 2 more. The points are turns, as with `shaken` |

The hero and every enemy can have any of them. The rules' `Status.h` holds the same list, and a new status is always a decision.

## Triggers

A trigger is what Gear, a find or an enemy does at a moment in the fight.

| Field | Holds |
|---|---|
| `when` | The moment it acts at, from the next table |
| `effects` | What happens, in order: at least one effect |

| Moment | When it comes |
|---|---|
| `fight_start` | Once, after the first turn's cards are drawn |
| `turn_start` | After each of the hero's turns' cards are drawn |
| `turn_end` | As the hero ends a turn, once the hand is discarded |
| `card_played` | After a card's effects, once the card is in its pile or in play. Gear isn't woken by its own play |
| `light_changed` | After the Light changes |
| `hurt` | After the hero loses health and lives, for Gear or a find. For an enemy, after that enemy does |
| `enemy_died` | After an enemy dies, unless it was the last, since the fight is then won. For an enemy, after another enemy dies |
| `fight_end` | When the fight is won, just before it's over |
| `place_entered` | When the run reaches a place on the map, from Chapter 16 |

The turns in these moments are always the hero's, even in an enemy's trigger.

A trigger must be at a moment its owner reaches, or it's refused. Gear goes into play after `fight_start`, so its triggers can't be at `fight_start` or `place_entered`. An enemy is never at a place on the map, so its triggers can't be at `place_entered`. At `place_entered` there's no fight, so a find's effects there can only heal the hero.

A trigger's `self` is whoever has it: the hero for Gear and finds, and the enemy for an enemy's trigger. Every effect in a trigger goes to `self` when its `target` is left out, except `damage`. A trigger's `damage` must name its target, and it can't be `chosen`, since nobody chooses at a moment.

## Perks

A perk changes a rule for as long as the hero has the find, or has the Gear in play. Unlike a trigger, it doesn't act at a moment.

```json
"perks": [ { "perk": "dark_hits_harder", "amount": 2 } ]
```

| Perk | What it changes |
|---|---|
| `ignore_dark_damage` | The Dark's extra damage doesn't hit the hero |
| `dark_hits_harder` | The hero's hits deal `amount` more in the Dark |
| `see_intentions_in_dim` | In the Dim, intentions still show in full |
| `map_sight` | The map shows `amount` more levels, from Chapter 16 |
| `survive_once` | Once, a killing blow leaves the hero on `amount` health instead, and the find breaks. Only a find can have it |

The three perks with an `amount` need one, from 1 to 999. The other two can't have one.

## `enemies.json`

```json
{
  "enemies": [
    {
      "id": "pale_crawler",
      "name": "Pale Crawler",
      "health": 24,
      "moves": [
        { "id": "bite", "name": "Bite", "kind": "attack",
          "effects": [ { "do": "damage", "amount": 6 } ] },
        { "id": "hunker", "name": "Hunker", "kind": "guard",
          "effects": [ { "do": "guard", "amount": 8 } ] }
      ],
      "pattern": [ "bite", "bite", "hunker" ]
    }
  ]
}
```

| Field | Holds |
|---|---|
| `id` | The enemy's id, unique among the enemies |
| `name` | The name shown for it |
| `health` | At least 1 |
| `moves` | At least one move. Each has an `id` unique within the enemy, a `name`, a `kind` (`attack`, `guard` or `trick`), and at least one effect |
| `pattern` | At least one id, each naming one of its moves or chances, made in order and then repeated |
| `triggers` | What it does at moments, as Gear and finds do. Left out, it has none |
| `chances` | Its chances between moves, as Chances and Rules explains. Left out, it has none |
| `rules` | The moves it makes once, when something happens, instead of its pattern's next step. Left out, it has none |

When one Drip Bat dies, the others go into a frenzy:

```json
"triggers": [
  { "when": "enemy_died",
    "effects": [ { "do": "apply_status", "status": "might",
                   "amount": 2 } ] }
]
```

## Chances and Rules

The upper caves' enemies only cycle through their patterns. Tougher ones also choose some moves by chance, and react to what happens:

```json
"chances": [
  { "id": "lunge_or_hide",
    "picks": [ { "move": "lunge", "weight": 2 }, { "move": "hide" } ] }
],
"pattern": [ "bite", "lunge_or_hide" ],
"rules": [ { "when": "health_below_half", "move": "hide" } ]
```

| Field | Holds |
|---|---|
| `id` | The chance's id, unique among the enemy's moves and chances |
| `picks` | At least two picks. Each names one of the enemy's moves with `move`, and has a `weight` from 1 to 99, which is 1 if it's left out |
| `when` | What a rule waits for: `health_below_half`, `alone` or `dark` |
| `move` | The move a rule makes: one of the enemy's moves or chances |

A rule's `health_below_half` means the enemy's health is below half its most, with the half rounded down, as every half is. Its `alone` means no other enemy is alive, and its `dark` means the Light is 0.

Each enemy plans its next move as each of the hero's turns starts, once the cards are drawn, and its intention shows that move. The first of its rules whose condition holds, if it hasn't used that rule yet, gives the move, and the pattern waits for the next turn. So each rule acts at most once a fight. Otherwise the pattern's next step gives it. When the move is a chance, the fights' random stream picks one of its moves, so replays and saves still come out the same.

When an enemy calls others, they join the fight at the right-hand end:

```json
{ "do": "summon", "enemy": "drip_bat", "amount": 2 }
```

The enemies it calls plan nothing until the next turn starts, so they don't act in the turn they arrive. A fight holds at most 5 living enemies, and a call past that does nothing.

## `finds.json`

```json
{
  "finds": [
    {
      "id": "spare_wick",
      "name": "Spare Wick",
      "text": "At the start of each fight, gain 2 Light.",
      "triggers": [
        { "when": "fight_start",
          "effects": [ { "do": "change_light", "amount": 2 } ] }
      ]
    }
  ]
}
```

| Field | Holds |
|---|---|
| `id` | The find's id, unique among the finds |
| `name` | The name shown for it |
| `text` | The words shown for it, with the same rule for its numbers as a card's |
| `triggers` | What it does at moments |
| `perks` | The rules it changes |

A find needs at least one trigger or perk. The list of finds may be empty.

## `encounters.json`

Which enemies make up each fight, and where in the cave it can happen. A fight's enemies come from an encounter of its place's kind in its zone, picked by chance, and the boss's from any boss encounter.

```json
{
  "encounters": [
    { "id": "crawler", "zone": "upper", "kind": "fight",
      "enemies": [ "pale_crawler" ] },
    { "id": "mother", "zone": "middle", "kind": "hard_fight",
      "enemies": [ "swarm_mother" ] }
  ]
}
```

| Field | Holds |
|---|---|
| `id` | The encounter's id, unique among the encounters |
| `zone` | `upper`, `middle` or `deep` |
| `kind` | `fight`, `hard_fight` or `boss` |
| `enemies` | From 1 to 5 enemy ids, each naming an enemy, from left to right |

A run needs a fight and a hard fight in each zone, and a boss. The rules' `checkRun()` says what's missing, though the loader takes a list without them, since the earlier chapters' tests have no encounters at all.

## `discoveries.json`

The short scenes a run can come across. Each time the caver reaches a discovery, one they haven't seen in this run is picked by chance.

```json
{
  "discoveries": [
    { "id": "still_water", "name": "Still Water",
      "text": "A pool lies still in the dark.",
      "options": [
        { "text": "Drink", "outcomes": [ { "do": "heal", "amount": 8 } ] },
        { "text": "Look closer", "outcomes": [ { "do": "mend_card" } ] }
      ] }
  ]
}
```

| Field | Holds |
|---|---|
| `id` | The discovery's id, unique among the discoveries |
| `name` | The name shown for it |
| `text` | The scene, as the player reads it |
| `options` | Two or three, each with its `text` and at least one outcome in `outcomes`, done in order |

| Outcome | What it does |
|---|---|
| `heal` | Gives back `amount` of health, up to full |
| `lose_health` | Takes `amount` of health |
| `gain_silver` | Gives `amount` of silver |
| `pay_silver` | Takes `amount` of silver. An option with it can be chosen only with that much, counting the silver that the option's earlier outcomes are sure to give |
| `gain_find` | Gives the find named by `find`, or if there's no `find`, one the hero hasn't got, by chance. A find the hero has, or one that broke in this run, is never given again, and the cache's silver comes instead, as it does when no find is left |
| `add_card` | Puts the card named by `card` into the deck |
| `pick_card` | Offers `amount` cards, from 1 to 5, to pick one or none |
| `remove_card` | Leaves a card of the player's choice behind |
| `mend_card` | Mends a card of the player's choice |
| `trim_lamp` | Raises the lamp's level by 1, up to 10 |

Every `amount` is from 1 to 999, and only the outcomes above that name one have it. The last three let the player choose, so an option has at most one of them, and it comes last.

## `tuning.json`

```json
{
  "startingHealth": 50,
  "startingDeck": [ "pick_swing", "pick_swing", "pick_swing", "pick_swing",
                    "brace", "brace", "brace", "brace",
                    "trim_the_wick", "trim_the_wick" ]
}
```

| Field | Holds |
|---|---|
| `startingHealth` | The caver's health at the start of a run: at least 1 |
| `startingDeck` | The card ids a run starts with: at least one, each naming a card |

The run's other numbers may be left out, and then they keep the design's, in brackets here:

| Field | Holds |
|---|---|
| `startingLamp` | The lamp's level at the start, from 0 to 10 (6) |
| `lampFall` | The levels the lamp loses as the caver first reaches the flooded middle, and again as the caver first reaches the deep, from 0 to 10, though never below 0 (0) |
| `startingSilver` | The silver at the start (0) |
| `fightSilverLeast`, `fightSilverMost` | The silver after a fight, by chance from the one to the other (10, 20) |
| `hardSilverLeast`, `hardSilverMost` | The same after a hard fight (25, 35) |
| `cacheSilver` | A cache's silver, once the hero has every find (50) |
| `rewardCards` | The cards offered after a fight, from 1 to 5 (3) |
| `restHeal` | The health a camp's rest gives back (15) |
| `commonPrice`, `uncommonPrice`, `rarePrice` | The trader's prices for cards (50, 75, 150) |
| `findPrice` | The trader's price for a find (150) |
| `removePrice` | The trader's price for leaving a card behind (75) |
| `commonOdds`, `uncommonOdds`, `rareOdds` | In each hundred cards offered, how many of each rarity, adding up to 100 (60, 37, 3) |
| `placeWeights` | How often each kind of place comes up where the map leaves it to chance: `fight`, `hardFight`, `discovery`, `trader` and `camp`, any of which may be left out (45, 12, 22, 8, 13) |

No number may be below 0, and each `Least` must be no more than its `Most`.

## The Numbers in the Text

The text on a card or a find must agree with what it does, so every number in it must be one of its own numbers. Those are each effect's `amount`, written without its sign, as "Lose 2 Light" writes a `change_light` of -2. They're also each `damage` effect's `times` when it's more than 1, each condition's `light`, and each perk's `amount`. The effects in Gear's and finds' triggers count too.

## When Something's Wrong

The loader reports every problem it finds, not just the first. Each one gives its file, the id of the entry (when there is one), and what's wrong. A file that can't be read, or isn't valid JSON, is a problem too, and the message says where the JSON broke. A program that gets problems shows them and stops; a test that gets them fails.
