# My Review, Chapter 19: the Seams

12 November 2026. The seams builder took John's fifth playtest where the run meets the card table, in a working copy of its own, while the content builder worked on the data in another.

## The One-Minute Look

- **Files:** 30 changed, adding about 490 lines and taking out about 200. None are new, and none are in `data/`.
- **Contracts:** none changed. Its job was to meet Chapter 19's, and it did.
- **Libraries:** none new.
- **Tests:** none removed. Three were rewritten for the new behavior, such as "Clicking a card that needs no target plays it at once", which now picks the card up. Five are new, so there are 398.
- **Size:** the largest file it touched is 461 lines, a test file.

## The Full Read

- **It met the contract with the least the rules could do.** A run's two take-back functions now refuse, in two lines. The card table hides Undo when its holder answers `InARun`, so the run's screens needed nothing new for that.
- **Every card takes two steps.** A click picks a card up, and the second click plays it, above the hand or on an enemy. Clicking the card again or pressing Escape puts it back. A button still does what it says, so End Turn with a card picked up ends the turn.
- **It found a problem I hadn't asked about.** Escape on any run screen went back to the title, so with a card picked up, Escape would have thrown John out of his run. Now Escape closes the log first, then a pile, then puts the card back, and only then leaves.
- **It showed its timings, before and after.** A Pick Swing's hit now lands 150 ms after the second click instead of 310. An enemy's hit lands as its lunge reaches the caver, not as it pulls back.
- **It drew pictures from the tests' canvas,** to show the layout without a window. They went in my scratch folder, outside its working copy, and it said where.

## What Went Back

- **Follow-up 1:** the table worked out that it was in a run from the take-back answer, since only a run gives `InARun`. That's right for Undo, which is about take-backs, but the last button's word, Continue, came from it too. A gentler setting that let a run take back would have turned it into New Fight again. Now the run names the button, as it already named the words under the ending, from one name, so the two can't drift apart. A new test gives a fight that can take back the name Continue, and it shows both.

## The Checks

The one command passes on all three presets, with 12 checks each. The tests program has 398 test cases, all passing.

## For the Book

- **A shortcut can give one answer two meanings.** "Can this be taken back?" quietly became "Is this a run?" It was true on the day, and it would have broken on the first day it wasn't. A reviewer's job is to ask what each thing is for.
- **The best fix used a door that was already open.** The run already told the table what to say at the end, so naming the button was one more word through the same door.
- **A good builder looks past its brief.** Nobody asked about Escape, but two steps meant a card could be in hand when Escape was pressed, and it followed that through.
