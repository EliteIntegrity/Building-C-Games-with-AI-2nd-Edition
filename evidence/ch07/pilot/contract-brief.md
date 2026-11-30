# The Contract Brief, Chapter 7 (Pilot)

18 November 2026. As for Chapter 6, the reader's AI writes this contract, from this brief, on the game as the pilot's own Chapter 6 left it. Only the random numbers and the hash are handed over whole, since every reader's game must turn a seed into exactly the same numbers. Word for word:

---

Write the contract for Chapter 7: a real fight, with chance that can be tested. As before, write the contract only: the public part of the rules' headers and the tests, with no code behind the headers.

First, copy three files from the book's repository, `contracts/ch07/src/rules`, into `src/rules` as they are: `Rng.h`, `Rng.cpp` and `Hash.h`. They're the book's random numbers and its hash, which every reader uses unchanged, so that the same seed deals the same deck in every reader's game. Use them, and don't change them.

Then read `docs/DESIGN.md`. This chapter brings in the starting deck, shuffled from the fight's seed when the fight starts and whenever the draw pile runs out. It brings the lamp: the Light, which burns down as the design says, and the three levels, Bright, Dim and Dark, that decide how much of each enemy's next move the player sees. It brings Trim the Wick, the Pale Crawler's moves and pattern, and losing when the caver's health reaches 0. And a fight can be recorded, as its seed and its choices, and replayed to exactly the same end, which a hash of the whole fight proves.

Later chapters build on these names, so your contract must use them:
- Effects gain `Draw`, `GainStamina`, `ChangeLight` and `SetLight`, and targets gain `AllEnemies`, `RandomEnemy` and `Hero`, with `Self` meaning whoever acts.
- An enemy's definition gains its `moves`, each a `MoveDef` with a `MoveKind` (Attack, Guard, Trick) and effects, and a `pattern` of move ids, found by `findMove()`. The catalog gains `starterDeck()`.
- The events gain `Shuffled`, `LightChanged`, `EnemyMoved` and `FightLost`.
- The fight gains `MAX_LIGHT` and `BRIGHT_LIGHT`, a `Visibility` (Bright, Dim, Dark), and the setup's `light`, `seed` and `shuffleDeck`, which tests turn off to keep a deck's order. Each enemy knows its place in its pattern.
- The View: an `Intention`, an `EnemyView` and a `FightView`, holding only what the player may see, with the draw pile sorted so its order stays secret. The fight gives `view()`, `visibility()`, `seenIntention(enemy)`, `seed()` and `hash()`.
- In a new `Record.h`: `RULES_VERSION`, a `Record` of the version, the seed and the choices, with `toText()` and `fromText()`, and `replay(fight, record)`.
- The test helpers gain `firstFight()`, the first real fight against the Pale Crawler from a fixed seed, and `playSimply(fight)`, a player that plays the first card it can, at the first living enemy, and ends its turn when it can't.

Then write the tests, in `tests/contracts/Chapter07Tests.cpp`, with real numbers: the random numbers, the shuffle, the starting deck, the lamp, the Crawler's pattern, what the View shows at each level of Light, losing, records written and read back, and a golden record. That's one fight played by `playSimply()`, saved with its hash as files under `tests/records`, which must replay to the same hash on every build. Earlier tests must still compile, and pass once the code is written, so `setupWith()` keeps a deck in its order.

When you're done, tell me what you wrote, what you chose that this brief didn't say, what you left for the builder, and anything you think the contract should settle but couldn't.
