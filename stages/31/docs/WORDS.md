# Wickdown: What a Player Is Told

From Chapter 28, these are the rules for the words a player is told that the screens and the runner's show both say, and for three things the AI player in Chapter 26 couldn't tell from them: why the Light fell by 2 when the lamp burns down by 1, what a camp's mend does before choosing it, and where the Dark begins. This file is part of the contract, with the words part's shared headers, `src/words/Words.h` and `src/words/Journal.h`, the comments in `src/rules/Event.h` and `src/rules/Fight.h` on a LightChanged event's by and id, and the tests in `tests/contracts/Chapter28TellTests.cpp`, and from Chapter 31 `tests/contracts/Chapter31TellTests.cpp`, so it changes only with the owner's OK. The Field Journal, which these words know of, is in `docs/JOURNAL.md`.

## The Words Part

Until Chapter 28 the runner's show copied the screens' words into its own ShowWords.cpp, in src/runner, since the runner may not use the screens, as its builder reported. From Chapter 28 those words live in one part both may use, the words part, `src/words`, in the namespace `words`:

- **What it holds:** every word the card table's tips, the enemies' names, a card's face, the map's labels and zones, and the new words below say, as `src/words/Words.h` gives them, and the Field Journal, `src/words/Journal.h`.
- **What it may use:** the rules' Views, `rules/View.h` and `rules/RunView.h`, `rules/Choice.h`, `rules/Event.h` and the vocabulary, the catalog among it, and nothing else: no front, so it can never tell what a View doesn't show, no content, no SDL, no screen and no file.
- **What may use it:** the screens, every folder of the screen part, the runner, the game and the tests. Not the bot, which counts a View and the catalog and reads no words, nor the rules, the content, the platform, the sound or the drawing layer.

The include check holds every part to this, as `AGENTS.md`'s table says. Once the words are there, the screens and the show say them only through the words part: the card table's tips are its words, the screens' own enemyName() and theEnemy() give way to its `words::enemyName()` and `words::theEnemy()`, and the show copies nothing, so its ShowWords.cpp goes. These names of what goes are in plain text, so the docs check passes once they've gone. A word only one of them says, such as a button's label or the show's line for a choice, stays its own, but for the card table's help, below, which the owner moved into the words part in Chapter 30.

`src/rules/View.h` holds `rules::STAMINA_PER_TURN` from Chapter 28, rather than `src/rules/Fight.h`, which still includes it, so the words part can say it without a front, as `rules::DARK_EXTRA_DAMAGE` moved in Chapter 26.

## What Changed the Light, and Why

**The rules say it.** From Chapter 28, every LightChanged event carries its by and id, as a hit's Damaged does, as `src/rules/Event.h` says: by, who changed it, `rules::HERO` for a card, a find, a piece of Gear or the lamp burning down, or the place of the enemy whose move or trigger it was; and id, the card, the move or the find whose effect it was, or the Gear card, for its trigger, empty for an enemy's own trigger and for the lamp burning down as the hero's turn starts. So a LightChanged by the hero with no id is the lamp's, and it's the only one. Like every by and id, they're never in the hash, so every golden record keeps its hash, and Chapter 14's check of every event's parts, `tests/contracts/PartCheck.cpp`, lets a LightChanged have them, and no parts, where it held every event but a hit's and a Guard's to none.

**The words say it.** `words::lightChangeWords()` says what changed the Light and why, for a LightChanged event, from its by and id, with the fight's View to name the enemies, and the catalog to name the rest:

- The lamp: "The lamp burns down by 1, as your turn starts.", with the fall's size.
- Anything else: what changed it, " raises the Light by " or " lowers the Light by ", the change's size and a full stop. What changed it is a card's or a piece of Gear's name, as in "Trim the Wick raises the Light by 1."; a find's name, as in "Spare Wick raises the Light by 2."; an enemy's move, as the enemy in a sentence, with a capital, and its move's name, as in "The left Wick Moth's Bite lowers the Light by 1."; or for an enemy's own trigger, the enemy alone, as in "The Glowworm Swarm raises the Light by 1."

Where an id is both a card's and a find's, the hero's find is meant if the hero has it, as the words part names the parts of a number.

**The fight says it**, wherever it shows a fight:

- **The fight's log:** each LightChanged's entry is its words, `words::lightChangeWords()`, with the View the log names everyone by.
- **The card table:** as each LightChanged's beat comes, the table shows its words beside the Light, from its beat until the next LightChanged's, or the end of the playing out, so the player sees why the Light moved as it moves.
- **The runner's show:** in a fight, under the lamp, a line for each LightChanged of the last choice, in order, each its words with the fight's View as the choice left it, so a player who ended a turn reads why the Light fell.

## Where the Lamp's Bands Begin

`words::bandWords()` says where each of the lamp's three bands begins, as the design's table gives them: "The Bright is Light 4 to 10, the Dim 1 to 3, and the Dark 0." `words::bandLabel()` gives each band's label: "Bright 4-10", "Dim 1-3" and "Dark 0". They're shown where the Light is:

- **The lamp's tip,** `words::lightWords()`, has them as its second sentence, after "Light 6. " or whatever the Light is, before what the band the Light is in lets the caver see.
- **The card table** shows the three labels beside the Light, the band the Light is in lit, the others dimmed, so where the Dark begins is never a guess.
- **The runner's show** says the lamp's tip, so it has them too.

## What a Camp's Mend Makes

`words::mendWords()` says what mending a card makes of it: "Mend ", its name, " into ", and its mended form as `words::cardWords()` writes it, as in "Mend Pick Swing into Pick Swing+: 1 Stamina, Attack. Deal 8 damage." A card with no mended form has none. It's shown before the choice is made:

- **The camp's screen:** in its deck of cards to mend, each card that can be mended shows what it would become, its mended form's name and text, beside it or on it, so mending is never a gamble.
- **The runner's show:** at a camp, each Mend choice's line says its card's `words::mendWords()`.

## The Card Table's Help

From Chapter 30, with the owner's OK to change `src/words/Words.h`, the card table's first-turn help and its aim line are the words part's, as every screen's words are, though the runner's show doesn't say them, as `docs/SHIP.md` says. `src/screen/table/TableHelp.cpp` draws them, and says nothing of its own:

- **The first turn's two lines:** `words::playHelp()`, exactly "Click a card to pick it up, or drag it to play it.", and `words::nextMoveHelp()`, exactly "Over each enemy is the move it makes when you end your turn."
- **The aim line:** `words::aimWords()`, what a card picked up will do to the enemy it's aimed at: the card's name, " at ", the enemy as `words::theEnemy()` names it in a sentence, ": " and the card's own text, as in "Pick Swing at the Pale Crawler: Deal 5 damage". A card the catalog hasn't, or an enemy the View hasn't, has none.

Their tests are in `tests/contracts/Chapter30Tests.cpp`.

## The Supplies

From Chapter 31, with the owner's OK to change `src/words/Words.h`, the words of the caver's supplies, as "Supplies" in `docs/DESIGN.md` gives them, are the words part's, and the screens and the runner's show say them only through it. The rules are in `src/rules/Run.h` and `src/rules/Fight.h`: a run's View holds the pack, `rules::RunView`'s `pack`, and a fight's View the numbers of its supplies' cards, `rules::FightView`'s `supplies`. `rules::PACK_SIZE`, 2, is in `src/rules/RunView.h`, rather than in `src/rules/Run.h`, so the words part can say it without a front.

**The words:**

- **What the pack holds:** `words::packWords()`, from the run's View. With nothing in it, "Your pack is empty. It holds 2." With something, "In your pack: ", the supplies' names, in the order they were packed, with " and " before the last and ", " between the others, and then ". Room for 1 more." while it has room, with however many more it has room for, or ". It's full." once it hasn't: "In your pack: Lamp Oil. Room for 1 more." and "In your pack: Lamp Oil and Flare. It's full." Its numbers are `rules::PACK_SIZE`'s.
- **What packing does:** `words::packingWords()`, exactly "A Used-up card can go in your pack instead: it's in your hand as every fight starts, until you play it, once."
- **A card packed:** `words::packedWords()`, for a CardPacked event, its card's name and " goes in your pack.", as in "Lamp Oil goes in your pack.", and for any other event, nothing.
- **The button and the mark:** `words::PACK`, exactly "Pack", which each of the reward's buttons that packs a card says, and `words::SUPPLY`, exactly "Supply", the card table's mark on a supply.

**The screens say them,** asking and showing through the fronts, as they do now:

- **The cards offered:** the reward's screen, `screen::run::RewardScreen`, has under each card offered that can be packed, as the run allows `rules::Choice::packCard()` at the card's place, a button that says `words::PACK`, and a click on it asks to make that Choice. A click on the card still asks to take it, and Take None to take none. Under the cards, at every offer, it says what the pack holds and what packing does, as one line, `words::packWords()`, a space and `words::packingWords()`, wrapped where it must be, so a full pack says it's full where there's no Pack button.
- **The map:** among what has happened at the place, as the map's screen shows it, each CardPacked's words, `words::packedWords()`, whole, as a CardGained's are shown.
- **The card table:** each card in the hand that's one of the fight's supplies, by its number in the View's `supplies`, carries `words::SUPPLY` on its face, turned with it in the fan, so a supply is never mistaken for the same card drawn from the deck. No other card carries it.
- **The sound:** a CardPacked plays the cue a CardGained plays, `sound::Cue::RunCardGained`, as `screen::eventCue()` gives it and `src/sound/Cues.h` says beside the cue, with no sound of its own, as the owner decided.

**The runner's show says them:**

- **Where it shows the deck,** between fights, under the deck's cards, what the pack holds, `words::packWords()`.
- **At an offer,** under the cards offered, what packing does, `words::packingWords()`; and each PackCard's line among the choices, which starts with its record's line, such as "pack 1", as every choice's does, says "Pack ", the card's name and ".", as in "Pack Lamp Oil.", as a TakeCard's says "Take Lamp Oil.".
- **A card packed:** between fights, under what the pack holds, the words of each CardPacked event the last choice made, `words::packedWords()`.
- **In a fight,** as the owner decided, each card in the hand that's one of the fight's supplies, by its number in the fight View's `supplies`, has its line end with a space, `words::SUPPLY` and a full stop, after its place and its words, as in "0  Lamp Oil: 1 Stamina, Skill, Used up. Gain 3 Light. Used up. Supply.", so the show marks a supply as the card table does. No other card's line says it.

Their tests are in `tests/contracts/Chapter31TellTests.cpp`, and the rules' in `tests/contracts/Chapter31Tests.cpp` and `tests/contracts/Chapter31FightTests.cpp`.

## The Tests

`tests/contracts/Chapter28TellTests.cpp`: every LightChanged's by and id, in real fights, for a card, the lamp, an enemy's move and its trigger, a find and a piece of Gear; their words, exactly; the fight's log; the bands, in words and beside the Light on the card table; a camp's mend, in words and on the camp's screen; the runner's show, after a turn and at a camp; and the include check, which keeps the words part from a front, and lets the screens, the show and the game use it, and not the bot. Until the builder writes them, `src/words/Told.cpp` is a stand-in that says nothing, `src/words/Words.cpp` says what the runner's show said, word for word, and the rules give a LightChanged no by or id, so their cases fail, as they should.

`tests/contracts/Chapter31TellTests.cpp`, from Chapter 31: the supplies' words, exactly; the reward's Pack buttons, under the cards that can be packed and only those, what a click on each asks, and the line under the cards, with room and full; a card packed, on the map's screen, and its cue; the card table's mark, on a supply alone, with the same card drawn from the deck beside it, and gone once it's played; and the runner's show, at an offer, after a card is packed, and in a fight with a supply in the hand. Until the builder writes them, the supplies' words in `src/words/Supplies.cpp` are stand-ins that say nothing, and the screens and the show say none of it, so their cases fail, as they should.
