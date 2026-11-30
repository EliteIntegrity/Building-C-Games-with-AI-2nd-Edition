# Wickdown: The Data Files

The game's content lives in three JSON files in `data/`. The content part reads them, checks every entry, and fills the rules' catalog. This document is a contract, like the rules' headers: the files must follow it, and the loader refuses anything that doesn't.

Every file is one JSON object. Ids are lowercase letters, digits and underscores, starting with a letter, such as `pick_swing`. A field the format doesn't name is refused, so a misspelled field is caught rather than ignored.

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
| `rarity` | `starter`, `common`, `uncommon` or `rare` |
| `cost` | Its Stamina cost, from 0 |
| `text` | The words printed on it. Every number in them must be the `amount` or the `times` of one of its effects |
| `effects` | What it does, in order: at least one effect |

## Effects

| Field | Holds |
|---|---|
| `do` | `damage`, `guard`, `draw`, `gain_stamina`, `change_light` or `set_light` |
| `amount` | A whole number. For `change_light` it may be negative but not 0; for `set_light` it's 0 to 10; for the rest it's at least 1 |
| `times` | How many times a `damage` effect hits: at least 1, and 1 if it's left out |
| `target` | `chosen`, `all_enemies`, `random_enemy`, `self` or `hero` |

When `target` is left out, a card's `damage` goes to the `chosen` enemy, an enemy's `damage` goes to the `hero`, and every other effect goes to `self`. A card can't target the `hero`, since a card's `self` is the hero, and an enemy's move can't target the `chosen` enemy, since nobody chooses for it.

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
| `pattern` | At least one move id, each naming one of its moves, made in order and then repeated |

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

## When Something's Wrong

The loader reports every problem it finds, not just the first, each with its file, the id of the entry (when there is one), and what's wrong. A file that can't be read, or isn't valid JSON, is a problem too, and the message says where the JSON broke. A program that gets problems shows them and stops; a test that gets them fails.
