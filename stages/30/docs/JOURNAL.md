# Wickdown: The Field Journal

From Chapter 28, these are the rules for the Field Journal, a bestiary that fills in as the caver meets each enemy, which John asked for after his fourth playtest: "yes, add the Field Journal." This file is part of the contract, with the journal's shared header, `src/words/Journal.h`, the words it shows, in `src/words/Words.h`, and the tests in `tests/contracts/Chapter28Tests.cpp`, so it changes only with the owner's OK.

## What It Is

Each enemy has an entry once it's been met, showing what the caver has seen of it: its name and painting, and each of its moves once the caver has seen that move made, with the words the card table's tips give it. A move's tip in a fight says what it does once the caver has seen it before. The journal is kept across runs.

It changes no rule. Nothing that decides a game reads it: not the rules, not the bot and not the runner's batches, and no record holds it, so every record replays as it did, and the design's "no unlocks between runs" still holds. It changes only what the caver is told.

## What It Records

`words::Journal` holds an entry for each enemy met, in the order each was first met, and nothing for one not met. Each entry, a `words::JournalEntry`, holds the enemy's id and the ids of its moves the caver has seen, in the order each was first seen. It holds only ids; what's printed on them comes from the catalog, as the View's ids do.

- **Met:** an enemy is met when the caver sees it in a fight: when it's in the fight's View, from the fight's first View, as the fight starts, or as it arrives.
- **Seen:** a move is seen when its enemy makes it, an `EnemyMoved` event, while the View as the choice was made named that move as the enemy's intention, the `move` of its `Intention`. That's where the lamp shows the move in full: in the Bright, and in the Dim with a perk that shows intentions there, such as the Canary Cage's or the Ear Trumpet's. A move made in the Dim that showed only its kind, or in the Dark, which hid it, isn't seen, so what the lamp hides stays hidden, in the journal as on the table. A move the View named but its enemy didn't make, because it died first, isn't seen either.

`words::noteFight()` notes one choice: given the fight's View as the choice was made, or `FightView{}` where there was no fight, as on the map before a fight's place, what the choice did, its events, a run's or a fight's, and the fight's View once it was made, every enemy in either View is met, from the left, and each move made as above is seen. Each enemy and each move is noted once, and it says whether anything was new. `words::hasMet()` and `words::hasSeen()` say what the journal holds.

## When

The game notes every choice that starts a fight or is made in one, as it makes it: in a run, from the choice that goes down to a fight's place to the choice that ends it, and in a practice fight too, from the fight's start, which isn't a choice, so the game notes the fight's first View then, with no events and no View before it. A practice fight meets and sees what a run's does, since the caver saw it. The dev screen's commands are choices, and are noted as any other.

## Where It's Kept

In the settings' save, `settings.txt`, as `game::SETTINGS_SAVE` names it, after the volumes, on every device, so a browser keeps it within the two saves `docs/PLATFORM.md` gives it. `words::journalText()` writes it: for each entry, in order, a line `met <enemy>`, and then a line `seen <enemy> <move>` for each of its moves, in order, each line ending with a line break. The settings' save is the volumes' text, as `screen::run::volumesText()` writes it, and then the journal's, so a journal that has met nothing saves the volumes alone, as before.

The game saves the settings whole, the volumes and the journal together, as it saves the volumes now: after each choice that put anything new in the journal, and whenever the volumes change. A save that fails is said as a keeping of the volumes that fails is said, on the title, until one works, since it's the same save, and the journal the game holds is kept for the next.

## An Older Save

`words::journalFrom()` reads the journal from the settings' save: a `met` line makes an entry, and a `seen` line one too, if the enemy has none yet, and then its move, each once, in the order the lines come. Every other line, the volumes' among them, and any line that isn't one of the two, with one id after `met` and two after `seen`, is passed by. `screen::run::volumesFrom()` already passes by the journal's lines, as it passes by any it doesn't know.

So a save from before Chapter 28, with the volumes alone, holds an empty journal, `Journal{}`, and no save at all is the same: the caver has met nothing yet. An id the catalog no longer has, as when the data is changed, stays in the journal, and is written back as it was read, but no screen shows it.

## What Shows It

- **The title:** a `words::FIELD_JOURNAL` button, "Field Journal", after Practice Fights, and before Full Screen where there's one, which opens the journal's screen, on every device.
- **The journal's screen:** `screen::run::JournalScreen`, which `src/screen/run/JournalScreen.h` gives. It shows one entry a page, in the journal's order, from the first: the enemy's name, as the catalog has it, its painting, as `screen::enemyPicture()` names it, and each move the journal has seen of it, in its order, as its name, a colon and a space, and `words::moveWords()`, wrapped to fit. It shows nothing of an enemy not met, or of a move not seen, and with nothing met, `screen::run::NOTHING_MET`. From the look survey, with the owner's yes, a list down the screen's left names each enemy it has a page for, in the journal's order, and never one not met; the page shown is marked in it, and a click or a touch on another name opens its page. Where more are met than the list holds, it shows the part of them that holds the page shown, with a line at its foot that says where the rest are, and the journal's Previous and Next turn it as they turn the page, so every enemy met can be reached. Its buttons, on every page, are `screen::run::JOURNAL_PREVIOUS` and `screen::run::JOURNAL_NEXT`, which turn the page while there's one that way, and are greyed out where there isn't, and `screen::run::JOURNAL_BACK`, which goes back to the title, as Escape does. It plays the click every button plays, at a click on a name too, and it's pointed at as every screen is.
- **The card table:** an intention's tip is `words::intentionWords()` with the game's journal, so where the lamp shows a move in full and the journal has seen it, the tip ends with a space and the move's words, `words::moveWords()`. The game hands the card table its journal through the fight's door, with `screen::debug::FightScreen::keepJournal()`, once, and the journal the tip reads is the one as the last choice left it.
- **The runner's show:** it has no settings' save, so its intentions are said with a journal made from its record's own fights, as the game's would be for a caver who had played nothing before that run, noted choice by choice as the show replays the record.

## A Move's Words

`words::moveWords()` says what a move does, from its effects in the catalog, as the card table's tips say it once the move is seen, and as the journal shows it: a sentence or more, ending with a full stop, that holds every number its effects hold, each effect's amount, and its times where it lands more than once, such as "It deals 4 damage to you, and lowers the Light by 1." for the Wick Moth's Bite. Two moves whose effects differ have words that differ.

## The Tests

`tests/contracts/Chapter28Tests.cpp`: what `noteFight()` meets and sees, and what it doesn't, on Views made by hand and in a real fight; the journal as text, beside the volumes, an older save and lines passed by; every move in the data in words, with its numbers; a seen move's tip; and the journal's screen, drawn on the recording canvas, with its pages and its buttons. Until the builder writes them, `src/words/Journal.cpp` and `src/words/Moves.cpp` are stand-ins that note nothing and say nothing, and `src/screen/run/JournalScreen.cpp` one that draws nothing, so their cases fail, as they should.
