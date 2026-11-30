# The Contract's Follow-Up, Chapter 6 (Pilot)

18 November 2026. Sent to the same contract writer after the review, `contract-review.md`. Word for word:

---

Thank you: that's a careful contract, and your proof with 32 planted bugs is exactly the check a contract needs. Your choices where the brief was silent stand. One decision, from your second question: when the draw pile runs out, the discard pile becomes the draw pile, in the order its cards went there, until Chapter 7 shuffles it. That way the design's deck can win the debug fight. Put that rule in the contract's comments where the turn's rules are, with a test that plays past the point where the draw pile runs dry. Check it against a throwaway version of the code as before, then delete that code again. Don't commit. Tell me briefly what you changed, and how you checked it.

---

## Its Report

The harness's counters for the follow-up: 26 tool uses, and about 11 minutes. Its whole session came to 478,162 tokens. What it said, word for word:

The rule is in the contract and tested. I checked it against a throwaway version of the code and then deleted that code. Nothing is committed.

## What I changed
- **The rule:** `Fight.h`'s rules of a turn now say: when a card is to be drawn and the draw pile is empty, the discard pile becomes the draw pile, in the order its cards went there. Chapter 7 shuffles it instead. When both piles are empty, the drawing stops.
- **A new event, `DrawPileRefilled`,** in `Event.h`, whose amount is how many cards came from the discard pile, and never 0. I added it because without it the screen can't follow cards moving from the discard pile to the draw pile. My `checkEventsAddUp` helper now follows it too, and checks that only an empty draw pile is refilled, with the whole discard pile.
- **The new test,** "When the draw pile runs dry, the discard pile becomes the draw pile":
  - It plays the design's deck of 4 Pick Swing and 4 Brace against the dummy.
  - Turn 2 draws the last 3 cards, then the refill happens, then 2 more cards come in the discard pile's order.
  - A Pick Swing drawn a second time wins the fight.
  - A 10-card deck checks that the discard pile isn't turned over until a card is actually needed.
  - The first-turn test now also checks that there's no refill when both piles are empty.
- **A file split:** `Chapter06Tests.cpp` would have gone past 500 lines. So the tests that span turns moved, unchanged, into a new `tests/contracts/Chapter06TurnTests.cpp`, along with the new test. The files are now 374 and 174 lines, and the new one is in `tests/CMakeLists.txt`. The shared 12-card deck moved into the test helpers as `mixedDeck()`.

## How I checked it
- **Real build:** everything compiles at `/W4 /WX`. `tests.exe` still fails to link on only the same three functions the builder writes, and the include check passes.
- **Throwaway code:** I wrote a stand-in implementation under the git-ignored `out/`, with the new rule. All 23 test cases pass, with 438 assertions.
- **Planted bugs:** I planted 40, one at a time, and every one was caught. Eight were aimed at the new rule:
  - no refill
  - the order reversed
  - the pile turned over as soon as the last card is drawn
  - the pile turned over at the start of the turn
  - the discard pile kept as well
  - no event
  - an event for 0 cards
  - a wrong count

  The other 32 are the earlier bugs.

When Chapter 7 adds the shuffle, the new test's order checks, and `checkEventsAddUp` assuming the order is kept, are what will need to change.
