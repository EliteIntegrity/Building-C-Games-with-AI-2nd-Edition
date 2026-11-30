# The Review of the Contract, Chapter 6 (Pilot)

18 November 2026. The lead's review of the contract the fresh instance wrote from `contract-brief.md`, before anything was committed. Its report is `contract-report.md` beside this file.

## The Quick Look

- **Twelve files:** three new (`Card.h`, `Effect.h` and `tests/contracts/Chapter06Tests.cpp`), and nine changed (`Catalog.h`, `Choice.h`, `Event.h`, `Fight.h`, the rules' and the tests' build lists, the include check's list and the test helpers). It touched nothing else, and wrote no code behind the headers.
- **The build:** everything compiles at `/W4 /WX`, Chapter 5's tests included, and the test program fails to link on the three functions nobody has written: `Catalog::findCard`, `needsTarget` and `FightState::describe`. That's what a contract with nothing behind it should do.
- **It closed Chapter 6's old trap itself.** The new test file is in the tests' build list, and the two new headers are on the include check's list, so no test can sit unbuilt.

## Against the Brief

Every name the brief pinned is there. Where the brief was silent, it chose, and said so:
- `describe()` belongs to the fight's state, not the fight, so a test can change one field of a copy and see the text change. The book's own contract put it on the fight.
- A card's number is its place in the setup's deck, from 0. The book's counts from 1.
- An event carries the whole `Card`, and Damaged's Guard used is `blocked`. The book's has `number`, `id` and `guarded`.
- It made up test content the design doesn't have, such as a husk with 3 health and a card that hits twice, because the two starting cards alone can't test Guard taking a hit, a card that hits twice, or a cost other than 1.

None of these is wrong: each is the kind of choice a brief leaves open. They mean the book's own tests would need its names changed before they could run against this game.

## Its Proof

It wrote a throwaway version of the code in its own ignored build folder, and all 22 test cases passed against it, Chapter 5's 5 and its own 17. Then it planted 32 likely bugs one at a time, such as Stamina carried over or Guard ignored, and some test failed for every one. Then it deleted the throwaway code, so the builder starts from nothing. That's the check the book's lead made on every contract, done unasked.

## Its Questions, and What Went Back

1. **Running out of cards.** With the design's deck drawn in its order and no shuffle until Chapter 7, the draw pile runs dry on turn 3, and the 20 damage dealt by then can't kill a 24-health Crawler. So the Chapter 6 game can't be won. The book's own builder found the same hole, but only while building. This one found it at the contract, where it's cheapest. **Sent back:** when the draw pile runs out, the discard pile becomes the draw pile, in the order its cards went there, until Chapter 7 shuffles it. Put it in the contract, with a test.
2. **Chapter 7's shuffle:** settled by Chapter 7's brief, whose setup gains `shuffleDeck`, which tests turn off.
3. **Enemies' Guard,** which can't run out until enemies have turns: fine for now.
4. **Retuning,** if Chapter 27 changes a starting card's numbers: a contract test changes then, deliberately, as a decision.
5. **The draw pile's order in the state,** which the View hides from Chapter 7: fine for now.
