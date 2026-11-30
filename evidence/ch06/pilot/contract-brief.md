# The Contract Brief, Chapter 6 (Pilot)

18 November 2026. In the book's build, the lead wrote Chapter 6's contract itself. John asked that the reader's AI write each contract instead, since handing the reader the contract's code isn't teaching them to use AI. So for this edition, this brief went to a fresh Claude instance, given only the game as Chapter 5 left it, in `C:\LCPPBBG\WITH AI\pilot` on the branch `pilot`, with its standing orders. The brief names what later chapters build on, and leaves the rest to the instance. Word for word:

---

Write the contract for Chapter 6: the fight's first two cards, and everything a card needs. A contract is the public part of the rules' headers, and the tests that say what the code behind them must do. Write the contract only, with no code behind the headers, since the next session writes that.

Read `docs/DESIGN.md` first. This chapter brings in Pick Swing (1 Stamina: deal 5 damage to an enemy you choose) and Brace (1 Stamina: gain 4 Guard). It also brings Stamina, 3 each turn, with what's unspent lost. Guard is taken before health, and is gone at the start of its owner's next turn. Each turn draws a hand of 5 from a deck drawn in the order it's given, since shuffling comes in Chapter 7. Played cards go to the discard pile, a card that needs a target takes an enemy, and the fight is won when the last enemy dies.

Later chapters build on these names, so your contract must use them:
- In a new `Card.h`: `CardKind` (Attack, Skill, Gear), `Rarity` (Starter, Common, Uncommon, Rare), `CardDef` (a card's definition: its id, name, text, kind, rarity, cost and effects), `Card` (one copy in a fight: its id, and a number unique in the fight), and `needsTarget(const CardDef&)`.
- In a new `Effect.h`: `EffectKind` (Damage, Guard), `Target` (Chosen, Self), and `Effect` (its kind, amount, times and target).
- The catalog gains its cards, found by `findCard(id)`, and `starterCatalog()` makes Pick Swing and Brace, with the ids `pick_swing` and `brace`, beside the Pale Crawler.
- `Choice::play(card, target)` plays the card at a place in the hand, on an enemy's place, with `NO_TARGET` for a card that takes none.
- The events gain Drew, Played, Discarded, StaminaChanged, GuardGained, GuardLost, Damaged (with how much Guard stopped), Died and FightWon, and an event can say which card, by its number and id.
- The setup gains the deck. The state gains Stamina, Guard for the hero and for each enemy, and the draw pile, hand and discard pile. `STAMINA_PER_TURN` and `HAND_SIZE` name the fixed numbers, and `describe()` writes the whole fight out as text, for tests.
- The test helpers gain `copies(id, count)`, `setupWith(deck, enemies)` and `idsOf(pile)`.

Then write the tests, in `tests/contracts/Chapter06Tests.cpp`: one for each rule above that the code could get wrong, with real numbers. Every earlier test must still compile, and pass once the code is written. Nothing is behind the new headers yet, so the build should fail until the code exists.

When you're done, tell me what you wrote, what you chose that this brief didn't say, what you left for the builder, and anything you think the contract should settle but couldn't.
