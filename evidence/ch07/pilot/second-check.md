# The Second Check, Chapter 7 (Pilot)

18 November 2026. After the pilot's Chapter 7 was committed as `a5543a2`, a fresh Claude instance was asked to run the book's own Chapter 7 tests against the pilot's game. It was given the pilot's folder, read-only access to `contracts\tests`, which holds the book's tests at the end of Chapter 7, its standing orders, and this brief, word for word:

---

The book this game follows has its own tests for Chapter 7, in its repository at `C:\LCPPBBG\WITH AI\contracts\tests\Chapter07Tests.cpp`, with its helpers in `TestHelpers.h` and `TestHelpers.cpp` beside it. Our Chapter 7 contract was written separately, from the same brief, so the book's tests won't compile here as they are. I want them as a second check on our game, beside the book's Chapter 6 tests, which are already in `tests/book`.

Copy `Chapter07Tests.cpp` into `tests/book`, and change only what it takes to compile against our contract: names, and conventions the two contracts chose differently, such as how a record is written as text, or where a header puts a type. Never change what a test checks. If a book helper is missing here, write it in `tests/book`, not in our contract's helpers. If a book test keeps files, such as a golden record, keep them in `tests/book`, apart from ours in `tests/records`. Add the file to `book_tests`, build it and run it.

Tell me which of the book's tests pass and which fail. For each change you made, and each failure, say whether it's a different name, a different convention or a different rule, and for a different rule, which game is right by `docs/DESIGN.md`, or whether the design leaves it open. And tell me whether our first fight deals the same opening hand from the same seed as the book's tests expect.

---

The harness's counters at its hand-back stood at 75 tool uses, 308,612 tokens and 1,325,990 ms, about 22 minutes. What it said, word for word:

---

I've copied the book's Chapter 7 tests into `tests/book`, adapted them, built them and run them: **26 of the book's 27 tests pass and 1 fails**. The book's 12 Chapter 6 tests still pass. In CTest, `tests` and the include check pass, but `book_tests` now reports a failure because of that one test.

**The failure: "The View hides the draw pile's order". A different convention.** The book's View lists the draw pile sorted by card id; ours sorts it by number. Both keep a shuffled pile's order secret, and the design leaves this open: `DESIGN.md` says nothing, and `ARCHITECTURE.md` only says the View never shows the draw pile's order. I left the test as the book wrote it. Its deck isn't shuffled, so sorted by number our pile is in its real order, and expecting our order would leave the test checking nothing.

**My changes to the copy**

| Change | Kind |
|---|---|
| `guarded` → `blocked` | Name (same as the Chapter 6 copy) |
| `findMove(*crawler, id)` → `crawler->findMove(id)` | Convention: ours is a member of `EnemyDef` |
| `firstFight()` → `firstFight(42)`, a new helper in `tests/book` | Convention: the book's first fight uses seed 42, ours seed 7; otherwise it's the same fight as the game's `starterFight(42)` |
| `fight.describe()` → `fight.state().describe()` | Convention (same as Chapter 6) |
| `Choice::play(n)` → `Choice::play(n, NO_TARGET)` | Convention (same as Chapter 6) |
| The Light event's `amount == 7` → `== 1` | Convention: our event gives the change, the book's the new Light (like Stamina in Chapter 6) |
| The reshuffle test turns `shuffleDeck` on | Convention: the book's switch only skips the opening shuffle, ours also skips the reshuffle. Its seven Braces look the same in any order, so nothing it checks changes |
| The intention's `seen`, and 0 for a hidden number → whether `kind` and `amount` are there | Convention: ours leaves out what the lamp hides |
| `toText(r)` and `fromText(text, r)` → `r.toText()` and `Record::fromText(text)` | Convention: ours gives back the record or nothing, so the check that a refusal leaves the caller's record alone has no record to check, and I removed it |
| `record 1 seed 42` → separate `version 1` and `seed 42` lines | Convention: how a record is written as text. Without this, the refusal test's texts would be refused for their first line, not for the bad choice they're meant to test |
| Three checks on the hit count (`times`) removed | Rule (below) |

**One different rule: the hit count.** The book's intention shows how many times a move hits, as well as its amount. Ours shows only the amount, so those three checks couldn't be written against our game. These and the record check above are the only checks I removed; nothing else in what the tests check changed. The design leaves this open: the Bright shows intentions "in full: the kind of move and its number". "In full" leans towards the book. No move so far hits more than once (Bite, Hunker, and Chapter 8's Swoop), so for now both games show the same thing.

**The opening hand: yes, as far as the book's tests fix it.** From seed 42 our first fight deals Brace, Pick Swing, Brace, Pick Swing, Brace. I confirmed that with a throwaway program built against our rules library. The book's tests never name a hand; they only check that one seed always deals the same hand, which passes. But they fix every number the hand comes from, and ours match all of them:
- the random numbers from seed 42;
- the shuffle order;
- the stream seeds;
- drawing from the front of the pile.

What they don't fix is the order of the starting deck (they only count 4, 4 and 2). So the book's game deals the same hand only if its starting deck is listed in the design's order, as ours is.

**The golden record:** the book's test made it from our game the first time it ran, so all it can show is that our game replays it the same way. It does, and our runner replays it to the same hash (`41d56ade7e87237c`). I converted the two files to LF line endings to match `.gitattributes`. Please commit both.

Nothing in `src/`, `tests/contracts` or `tests/records` changed. I also added notes to `AGENTS.md` that the one failure is expected and how to remake the book's golden record.

Decision for you: should CTest stay red until you settle the draw-pile difference? doctest's `may_fail()` on that one test would turn it green; I didn't add it, because that's a change the brief didn't cover.

**To check:** run the two commands from `AGENTS.md`, `cmake --build --preset windows-debug` then `ctest --preset windows-debug`. To see every change, run `git diff --no-index "C:\LCPPBBG\WITH AI\contracts\tests\Chapter07Tests.cpp" tests\book\Chapter07Tests.cpp`.

Files are in `C:\LCPPBBG\WITH AI\pilot`:
- `tests\book\Chapter07Tests.cpp` (new)
- `tests\book\TestHelpers.h`
- `tests\book\TestHelpers.cpp`
- `tests\book\records\first_fight.txt` (new)
- `tests\book\records\first_fight.hash` (new)
- `tests\CMakeLists.txt`
- `AGENTS.md`

---

## The Decision Sent Back

The lead's answer, in the reader's place, word for word, in `second-check-followup-1.md`:

Thanks. Keep our View as it is: both sort keys keep a shuffled pile's order secret, every real fight is shuffled, and the design leaves the key open. But CTest mustn't stay red, or we'll learn to ignore it. So mark that one book test as expected to fail, with doctest's `should_fail()`, and a one-line comment above it saying why: our View sorts the draw pile by number and the book's by id. Then, if our View ever changes to the book's way, the test will tell us. Change nothing else. Build, run CTest, and tell me what it says.

Its answer, after 4 tool uses and about a minute and a half, with the session at 315,943 tokens, word for word:

I marked "The View hides the draw pile's order" with `should_fail()` and put a one-line comment above it saying why. With that, CTest is green: `100% tests passed, 0 tests failed out of 3` (`tests`, `book_tests` and `includes`).

In `C:\LCPPBBG\WITH AI\pilot\tests\book\Chapter07Tests.cpp` it now reads:

```cpp
// Our View sorts the draw pile by number and the book's by id, so this fails
TEST_CASE("The View hides the draw pile's order" * doctest::should_fail())
```

Nothing else changed, and the build is clean. Run on its own, `book_tests` still prints the failed check, then `Failed as expected so marking it as not failed`. Its summary is `test cases: 39 | 39 passed`, `assertions: 20379 | 20378 passed | 1 failed`, `Status: SUCCESS!`, and it exits with 0. If our View ever sorts by id, the test will pass, and doctest will count that as a failure.

Two points:

- **`AGENTS.md` is now out of date.** The note I added this morning says CTest reports `book_tests` as failed. I left it alone because you said to change nothing else. I'd replace it with: "One of the book's Chapter 7 tests, "The View hides the draw pile's order", is marked `should_fail()`: it expects the View's draw pile sorted by card id, and ours sorts it by number. CTest passes while it fails, and reports it if it ever passes." Shall I?
- **`should_fail()` can hide a second failure.** It accepts the test as long as anything in it fails. So if another check in that test broke, such as its first check of the draw pile, nobody would hear about it. doctest's `expected_failures(1)` would report a second failure. I haven't made that change.

## The Second Answer

Good catches, and yes to both. Use `doctest::expected_failures(1)` instead of `should_fail()`, so a second failure in that test is still reported, and keep the comment above it. Then replace your note in `AGENTS.md` with the one you proposed, saying `expected_failures(1)` rather than `should_fail()`, and that CTest reports it if it ever fails more or less than once. Build, run CTest, and tell me what it says.

Its answer, after 11 more tool uses and about 3 minutes, with the session at 324,498 tokens, word for word:

I made both changes. The build is clean and CTest passes: `100% tests passed, 0 tests failed out of 3` (`tests`, `book_tests` and `includes`).

**The test** in `C:\LCPPBBG\WITH AI\pilot\tests\book\Chapter07Tests.cpp` keeps its comment and now reads:

```cpp
// Our View sorts the draw pile by number and the book's by id, so this fails
TEST_CASE("The View hides the draw pile's order" *
          doctest::expected_failures(1))
```

I wrapped the name onto two lines because it would have been 81 characters, the same way the file wraps another long test name.

Run on its own, `book_tests` still prints the one failed check, followed by `Failed exactly 1 times as expected so marking it as not failed!`. Its summary is `test cases: 39 | 39 passed`, `assertions: 20379 | 20378 passed | 1 failed`, `Status: SUCCESS!`, and it exits with 0.

**The note** in `C:\LCPPBBG\WITH AI\pilot\AGENTS.md` now reads:

> One of the book's Chapter 7 tests, "The View hides the draw pile's order", is marked `expected_failures(1)`: it expects the View's draw pile sorted by card id, and ours sorts it by number. CTest passes while it fails once, and reports it if it ever fails more or less than once.

I tested that last sentence in a scratch program outside the project. A test marked `expected_failures(1)` that fails no times, or twice, gets `Didn't fail exactly 1 times so marking it as failed!`, and the program exits with 1. So CTest would show `book_tests` as failed either way.

Nothing else changed. All of this is uncommitted, as the standing orders ask, including the two new files in `tests\book\records`.

Committed as `fb89bd1`, "The book's Chapter 7 tests, as a second check".

**A correction, 20 November 2026.** Chapter 7's writer checked the second answer's counters against the transcript: "11 more tool uses and about 3 minutes" counts from the first follow-up. The second answer's own were 7 tool uses and about 1.3 minutes.
