# The Second Check, Chapter 14

19 November 2026. After the book's Chapter 14 was committed as `0c7baea`, a fresh Claude instance was asked to run the first build's Chapter 14 tests against it, with read-only access to `contracts\ch14`, leaving out anything that tests taking a card back. The harness's counters at its hand-back stood at 64 tool uses, 223,775 tokens and 529,738 ms, about 9 minutes. What it said, word for word:

---

All 16 of the book's Chapter 14 tests that I copied pass. None fail, none needed marking as not comparable, and none found a rule where our game differs from the first build. I left one test out because it tests taking a choice back. `.\check.ps1` passed on all three presets. Nothing is committed.

**Pass (16):**
- **The parts of numbers:** "A plain hit has one part, the effect's own amount"; "A frenzied bat's Might shows in its intention and its hit"; "Shaken takes 2 off, and the floor stops a hit going below 0"; "Exposed adds its 2 as a part of the hit"; "In the Dark, an enemy's hit has the Dark's 2 as a part"; "Night Eyes adds its part to the hero's hits, and stops the Dark's"; "Guard gained shows its Footing as a part"; "Bleed's loss of health has one part, the Bleed"; "An intention shows its parts only in the Bright".
- **Where numbers come from:** "A hit and a Guard say who dealt them, and with what"; "A find's hit is by the hero, with the find"; "An intention names its move, but only in the Bright".
- **The dev screen:** "The dev screen gives a new copy of a card, into the hand"; "The dev screen sets the hero's health, from 1 to their most"; "A record keeps the dev screen's commands, as dev lines"; "A fight with dev commands replays the same from its record".

I checked the actual values compared, not just the totals. For example, the Shaken hit's parts come out as base 1, shaken -2, floor 1 in both the intention and the hit.

**Left out (1):** "A dev command can be taken back, since it shows nothing new". It takes back a dev command rather than a card, but it uses the same take-back feature (`canTakeBack()` and `takeBack()`) that `Chapter12UndoTests.cpp` tests. I took it to be covered by your "leave out taking a card back". A comment in the file says why it's missing. If you meant only cards, it couldn't run here anyway, since our game has no take-back at all.

**Changes (none of them is a rule):**

| Change | Kind |
|---|---|
| `Choice::play(card)` becomes `Choice::play(card, NO_TARGET)`, 6 places: ours has no default target | Name |
| `Choice::setHealth(n)` becomes `Choice::setHealth(n, NO_TARGET)`, 5 places: ours takes a target, and `NO_TARGET` is the hero | Name |
| `toText(record)` and `fromText(text, record)` become `record.toText()` and `Record::fromText(text)`. Ours returns a `std::optional`, so it's `replay(again, *read)` and `#include <optional>` | Name |
| In the Dim, `amount == 0` becomes "has no value": the book puts 0 for a hidden number, ours leaves it out | Convention |
| `number > 10` becomes `> 9`: the book numbers a deck's cards from 1, ours from 0 | Convention |
| Record text: the header `record 1 seed 42` becomes `version 1` and `seed 42` on two lines, and dev lines drop the word "dev" (`give brace`, `health 7`) | Convention |
| The bad lines change the same way: `dev give`, `dev health x` and `dev fly 3` become `give`, `health x` and `fly 3`. With no "dev" word, an unknown dev command is just an unknown line, so that last check repeats one in Chapter 7's tests | Convention |
| `firstFight()` becomes `firstFight(42)`: the book's first fight uses seed 42 and ours uses 7 | Convention |

No book helper was missing. The two the test needs beyond ours, `setupWith(deck)` and `firstFight(seed)`, were already in `tests/book`.

**Other edits:**
- `C:\LCPPBBG\WITH AI\pilot\tests\CMakeLists.txt`: the new file is added to `book_tests`, the chapter lists in two comments now include 14, and I rewrapped one comment so it stays under 80 characters.
- `C:\LCPPBBG\WITH AI\pilot\AGENTS.md`: the chapter list now includes 14, plus a short paragraph saying the Chapter 14 tests pass and which one isn't copied.

The book's tests as a whole now come to 130 passing. Chapter 11's skipped test is still skipped, and the four known expected failures (one in Chapter 7, three in Chapter 12) each still fail once, as marked.

To check: `git diff` plus the new file, `C:\LCPPBBG\WITH AI\pilot\tests\book\Chapter14Tests.cpp`. Then `.\check.ps1`, or just these tests with `.\out\build\windows-debug\book_tests.exe --source-file="*Chapter14Tests.cpp"`.

Committed as `c7c7b61`, "The first build's Chapter 14 tests, as a second check".
