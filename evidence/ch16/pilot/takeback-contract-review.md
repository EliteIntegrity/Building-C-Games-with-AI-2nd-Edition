# The Review of the Take-Back Contract, Chapter 16

26 November 2026. The lead's review of the contract in `takeback-contract-report.md`, before it was committed.

- **The quick look:** `Fight.h` gains `canTakeBack()`, `takeBack()` and `takeBackRefusal()`, with a `TakeBackReason` and a `TakeBackRefusal` holding the card and a sentence for the screen, and a paragraph in the fight's long comment. Stand-ins in `src/rules/TakeBack.cpp` let everything link. Twelve tests in `Chapter16TakeBackTests.cpp`, with helpers of their own, and the hash list written again. Nothing else changed.
- **Its proof:** working code behind the header passed all 407 tests, and 20 planted mistakes were each caught. The throwaway code is gone, and `Fight.cpp` is unchanged.
- **The checks:** every preset builds and every check passes but the test program, which fails exactly the 12 new tests, as a contract job should.
- **Its choices stand.** What happened counts, not what the card could do, so a draw from two empty piles doesn't stop a take-back, and a Light gain at 10 doesn't either. A dev screen's command can be taken back, since it shows nothing new. The reasons come in a fixed order, so Trim the Wick "drew a card". A take-back is no choice and no event, so no record holds it, which keeps the balance safe: nothing a player sees can be undone.
- **For later:** the run's refusal goes in the run's contract on its own branch, the screens' button and key come with the card table, and the first build's take-back tests become the second check once the code exists.

Committed as `4bb79db`.
