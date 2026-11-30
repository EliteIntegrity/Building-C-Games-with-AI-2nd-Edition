# The Design Note, Chapter 31

30 November 2026, 01:00. The lead's design for one-use supplies, the feature `docs/DESIGN.md` leaves out on purpose, written before the contract brief and in the design's own voice. It's built on the branch `supplies`, from `pilot` at `aa22c95`, which never merges, so the game itself keeps its design. The section "Supplies" below went into `docs/DESIGN.md` on the branch as it stands here, before the contract writer started.

---

## Supplies

From Chapter 31, as its lead designed them, on a branch of their own:

- **A supply is a card the caver carries in the pack, not the deck,** and only a card marked Used up can be one, such as Lamp Oil, a Flare or a Blasting Charge. In the deck, a Used-up card is gone for one fight. In the pack, it's gone for good once it's played. A card in the deck is help the caver hopes to draw, and a supply is help the caver chooses the moment for.
- **Getting one:** wherever cards are offered to choose from, after a fight or on a discovery's journal page, a Used-up card among them can go in the pack instead of the deck. It's one choice from the offer: take a card, pack one, or neither.
- **The pack holds two.** A full pack takes no more, and nothing in it can be thrown away to make room, so a supply is for using, not for saving.
- **Using one:** as each fight starts, before the first draw, every supply comes out of the pack into the hand. It stays there, as a Kept card does, until it's played. It's played as the card it is, for its cost, and at an enemy if its card needs one, and then it's used up, as its card says. Once the fight is over, a supply that was played is gone from the pack. One that wasn't goes back in the pack for the next fight.
- **The caver can always tell.** The hand marks a supply, so it's never mistaken for the same card drawn from the deck, and the cards offered say what the pack holds and what packing does.

---

## Why It's Built This Way

- **The game already has one-use things.** A card marked Used up is spent for the rest of a fight, and the cards that are, such as Lamp Oil, Flare, Boulder Wall and Blasting Charge, are mostly things a caver would carry. A supply is one of them spent for the rest of the run instead. So the vocabulary already says everything a supply does, and there's nothing new to learn and nothing new to draw.
- **Small, as a reader's adventure should be.** No new data file, card, effect, picture or sound. The card table already plays a card from the hand, at an enemy where it needs one. The rules gain a pack, one new choice, packing, and a fight that starts with the supplies in its hand. The reward screen gains a button under each card that can be packed, and the hand gains a mark.
- **A real choice at every offer.** A card in the deck comes back in every fight, but only when it's drawn. A supply is there from the first turn, but only once. That's a choice of the kind the design already asks for at every reward, and about one offer in three holds a card that can be packed, so it comes up in every run.
- **The same dice, and the same hash.** Packing draws no random number, and a run that packs nothing is the same run, choice for choice and hash for hash. Nothing in the data changes, so neither does its fingerprint. So every record made before supplies still replays, and the golden records, the golden batch and the rules' version stay as they are.

## What Stays Out

- The trader sells no supplies, and no cache, camp or other outcome gives one.
- A camp mends only the deck, so a supply can't be mended.
- There are no supplies in a practice fight, Try a Fight, or a fight the dev screen sets up.
- The bot never packs, so its runs and the balance runs are as they were. Judging the supplies with the bot would be a good next step, but not for a small adventure.
- The map shows nothing of the pack. The cards offered and every fight do.
- The expedition log stays the seed, how far the caver got, the deck and the finds.

## Where It Touches the Code

- **The rules:** the pack in the run, its state, its View and, for tests, its setup; a new choice in the Reward phase, packing the card at a place in the offer, written `pack 1` in a record; a run event for it; the fight's supplies, in its setup, which come into the hand as the fight starts, stay as Kept cards do, and show in its View, so the hand can mark them; and the run taking each supply that was played out of the pack as the fight ends.
- **The screens:** a Pack button under each card on offer that can be packed, and a line saying what the pack holds and what packing does; a mark on a supply in the hand.
- **The words:** what the screens and the runner's show both say of the pack, from the words part.
- **The runner:** the show names the pack and a card packed.
- **The bot:** nothing, but that the legal Choices at an offer now hold packing, which it never picks.
- **The data:** nothing.

## Since

The note above is as the lead wrote it before the contract. Three things were added to it on the way, each the lead's own yes to a question, as `contract-verdicts.md` says: the map says "Lamp Oil goes in your pack." just after a card is packed, as it says a card taken joins the deck, though it still shows nothing of the pack itself; a card packed plays the cue a card taken plays; and the runner's show marks a supply in a fight's hand, as the card table does.