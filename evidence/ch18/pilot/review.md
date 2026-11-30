# The Review, Chapter 18

26 November 2026. The lead's review of the work in `builder-report.md`, before it was committed on the branch `content`.

- **The quick look:** only `data/cards.json`, `data/enemies.json` and `data/finds.json` changed, by additions alone: 58 cards, 20 enemies and 17 finds. Every file loads with no problems.
- **The checks:** every preset builds, and every check but the test program passes. The test program fails one assertion, in the run builder's `tests/engine/DesignCardTests.cpp`, which counts every card in the data and so fails on any new one. That's the run builder's file, so the fix went to the run builder, for the merge, with a second note: the test of every card with each find grew from 5 to 22 seconds in Debug.
- **What it proved:** a throwaway harness fought every enemy alone, in twos and in threes, with both decks and every find, from three seeds each, and all 11,232 fights ended with their events adding up.
- **The follow-up:** the Gas Pocket dealt itself 999 to leave the fight, which would have woken every death trigger in it. It now keeps swelling and bursting until it's killed.
- **For the merge:** where each enemy appears, each card's mended form, and the names. The builder named the boss "Unlit" and the Lamp Thief without "The", since the screens put "The" before a name, and the book calls the boss The Unlit, so the table must show it that way.
- **What stays** is decided after the merge, once the run can offer the cards and the bot can play them.

Committed on `content` as `20963ad`.
