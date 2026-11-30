# My Review, Chapter 12

11 November 2026. Smarter enemies: plans, chances, rules and calls, with the Tunnel Worm and the Swarm Mother. Then, after John's second playtest, taking a card back. The chapter's lesson is the AI's bad habits, so the review looked for them.

## The One-Minute Look

- **Files:** 39 touched, adding about 1,900 lines and taking out 290.
- **Contracts:** none changed, apart from two private members in `Fight.h`, which the header allows. The builder pointed them out anyway.
- **Libraries:** none new.
- **Tests:** no old test changed or was removed. Its 23 new tests are in three new files, all in the build.
- **Size:** the largest new file is 332 lines.

## The Full Read

- **Planning** is in one file, `Plans.cpp`, in the order the contract asks.
- **References** were this contract's trap. Calling enemies in grows the list of enemies, so a reference into it can be left pointing at freed memory, and the tests may not notice. The builder held a reference only where its comment says nothing can call an enemy in, and read the list again after anything that might. Its loops that run while enemies may arrive work from places listed beforehand, or from the count of enemies as the turn began.
- **That count** makes newcomers wait for the next turn. It's neater than my proof's list of arrival turns.
- **One edge my contract left open** was half of an odd health. The builder rounded it down, as the design rounds every half, where my proof didn't. Its reading went into the contract, with a test.
- **The numbers** came from a simulator it wrote, which played 5,000 seeded fights through the real rules. Its bot saw only what a player sees. That's Chapter 26's bot, early and unasked, and kept out of the repository. It found that going straight for the Swarm Mother is a trap, since every death gives the bats Might.
- **The Swarm Mother's chance** wasn't in the brief, but the design asks it of every hard fight, and the builder said so.

## The Bad Habits

- **Weakened tests:** none. No old test changed.
- **Saying it's done when it isn't:** it said plainly that "Won't act" can't appear in play yet, since no enemy calls another in during your turn. It showed the display working with a made-up enemy instead.
- **Choosing silently:** none. It listed its six choices, and asked nothing it could have answered from the documents.

## What Went Back

John played the build after Chapter 11 and asked for undo. Then he asked for the balance to come first: "overrule everything I have said if there is the slightest chance I will mess up the balance". Undo can't change the balance if it never shows the player anything new. So it went into the contract with that limit: a card that drew a card, used chance or raised the Light stays played, and End Turn and a decided fight are final. John's answer: "End turn/win/lose/map moves 100% final."

- **Follow-up 1:** Undo and Ctrl+Z, greyed with the reason when they can't be used, and a note that the Brass Compass waits for the map. The rounding test passed without a change.

The builder takes a card back by keeping a copy of the fight from before each card. My proof plays the fight again from the start instead. Both pass the same contract tests, which is the book's point: the contract says what must happen, not how.

## The Checks

Both presets built from clean with no warnings, and all 6 CTest checks pass in each. The tests program has 234 test cases, all passing, and the golden replay still prints 13209838092158178478.

## For the Book

- **A playtest became a contract within the hour.** John's note led to my decision on the limit and his yes. Then came the contract and its tests, and then the builder's work.
- **The balance came first,** as John asked. Undo was limited so that it can't change it.
- **Two ways to meet one contract:** a copy of the fight before each card, and playing the fight again. Neither is the book's, and both pass.
