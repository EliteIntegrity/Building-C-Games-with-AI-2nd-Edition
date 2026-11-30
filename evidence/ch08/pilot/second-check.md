# The Second Check, Chapter 8

19 November 2026. After the book's Chapter 8 was committed as `3bc97c5`, a fresh Claude instance was asked to run the first build's Chapter 8 tests against it. It was given the game's folder, read-only access to `contracts\ch08`, its standing orders, and this brief, word for word:

---

The book's first build of this game has its own tests for Chapter 8, in `C:\LCPPBBG\WITH AI\contracts\ch08\tests\Chapter08Tests.cpp`, with its helpers in `TestHelpers.h` and `TestHelpers.cpp` beside it, and its data format in `contracts\ch08\docs\DATA.md`. Our Chapter 8 contract was written separately, from the same plan, so those tests won't compile here as they are. I want them as a second check on our game, beside the first build's Chapter 6 and 7 tests, which are already in `tests/book`.

Copy `Chapter08Tests.cpp` into `tests/book`, and change only what it takes to compile and run against our contract: names, and conventions the two contracts chose differently, such as how the JSON in a test's text is laid out, or what a problem's message says. Never change what a test checks. If a book helper is missing here, write it in `tests/book`, not in our contract's helpers. If one of its tests can't be made to check the same thing in our game at all, mark it as not comparable, with a comment saying why, rather than forcing it to fit. Add the file to `book_tests`, build it and run it.

Tell me which of the first build's tests pass, which fail, and which aren't comparable. For each change you made, and each failure, say whether it's a different name, a different convention or a different rule, and for a different rule, which game is right by `docs/DESIGN.md` and `docs/DATA.md`, or whether the design leaves it open.

---

The harness's counters at its hand-back stood at 73 tool uses, 200,768 tokens and 589,882 ms, about 10 minutes. What it said, word for word:

---

I copied the first build's Chapter 8 tests into `tests/book`, added them to `book_tests`, and built and ran them. All 13 pass against our game, none fail, and none had to be marked not comparable. Nothing is committed.

**Passing (13 of 13):**
- The data files load without problems
- The Drip Bat is in the data, as designed
- Two Drip Bats fight at once
- A small valid set of files loads
- Broken JSON is refused, saying where it broke
- An effect the format doesn't know is refused
- A misspelled field is refused
- A repeated id is refused
- A pattern that names a missing move is refused
- A card's text must match the numbers in its effects
- The starting deck can only name cards that exist
- Every problem is reported, not just the first
- The fingerprint follows the content, not the spacing

**The changes.** I ran the file before each change, to be sure each one was needed:

1. **Different name.** `findMove(*bat, "swoop")` became `bat->findMove("swoop")`, because the book has a free function and ours is a member. This was all it took to compile.
2. **Different convention: the files' layout.** The book's `cards.json` and `enemies.json` are an object holding the list, as in `{ "cards": [...] }`. Ours are a bare list. With the book's layout, 9 of 13 failed, because our loader refuses the whole file ("must be a list of cards, not an object") and never checks the entries. I changed the two valid sample files and the list the repeated-id test builds.
3. **Different convention: an effect's target.** The book's format lets you leave the target out, and it then means the chosen enemy on a card and the hero on a move. Ours needs it written on damage and guard effects. So Jab's effect gained `"target": "chosen"` and Nip's gained `"target": "hero"`.
   - Both formats load these as the same effects, so I count this as how the file is written, not a rule. DESIGN.md says nothing about the files.
   - Without it, three tests failed on `effect 1: "target" is missing`. One was the text test, because our loader only checks a card's text once its effects are fine.
4. **Different convention: a problem's words.** For a repeated id, ours says `an earlier card has the same id`, and the id appears only in the problem's entry. The book's message names the id too. The test now looks for "the same id" in the entry `jab`. This was the fourth test still failing after the layout change.

The broken-JSON test still uses the book's `{ "cards": [ `, because that's broken JSON in our layout too. A comment there says so.

None of the changes was a different rule, and nothing failed, so there was no rule to judge against DESIGN.md and DATA.md.

**Other files:**
- `tests/CMakeLists.txt` adds the file to `book_tests`, and its comments now say Chapters 6, 7 and 8.
- AGENTS.md's description of `book_tests.exe` now says the same.
- No helper was missing, so both helper folders are untouched.

**How to check:** in the developer shell, build with `cmake --build --preset windows-debug`, then run `ctest --preset windows-debug`. The Debug build has no warnings under `/W4 /WX`, and CTest passes all three of tests, book_tests and the include check. `book_tests` runs 52 cases and all pass. Its one failed assertion is the Chapter 7 draw-pile test that's already marked as expected to fail. To run just these tests: `.\out\build\windows-debug\book_tests.exe --source-file=*Chapter08*`.

**What this check doesn't reach:** the two formats' rules differ in places none of the book's tests touch. Ours:
- allows an empty list of effects, and damage or Guard of 0
- refuses `gear` until Chapter 11
- lets a card target the hero
- checks a card's text both ways: every amount other than 1 must also appear in the text
- requires a move's kind to match its effects
- caps numbers at 999

I haven't judged these against the design. I can if you want.

Files:
- C:\LCPPBBG\WITH AI\pilot\tests\book\Chapter08Tests.cpp (new)
- C:\LCPPBBG\WITH AI\pilot\tests\CMakeLists.txt
- C:\LCPPBBG\WITH AI\pilot\AGENTS.md

---

No decision was needed, so nothing went back. The differences the check couldn't reach are the lesson: a second check covers only what its own tests test.

Committed as `66327bc`, "The first build's Chapter 8 tests, as a second check".
