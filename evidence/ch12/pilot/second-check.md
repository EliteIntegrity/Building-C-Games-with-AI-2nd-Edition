# The Second Check, Chapter 12

19 November 2026. After the book's Chapter 12 was committed as `a4da2b6`, a fresh Claude instance was asked to run the first build's Chapter 12 tests against it, with read-only access to `contracts\ch12`, leaving out the take-back tests, which our game doesn't have yet. The harness's counters at its hand-back stood at 79 tool uses, 292,348 tokens and 862,805 ms, about 14 minutes. What it said, word for word:

---

I've ported the book's Chapter 12 tests. Of the 22 that run, 17 pass, 5 fail, and none had to be marked not comparable. `tests`, `includes` and `runner` still pass, but CTest now reports `book_tests` failed, on just those five. I didn't mark them as expected failures, because each one is a real rule difference and how to settle it is your call. Nothing is committed.

## Pass (17)
- **`Chapter12Tests.cpp`, 13 of 16:**
  - both `pick()` tests
  - a chance's move is planned, shown and made
  - the same seed gives the same plans
  - chances draw only from the Fights stream
  - a plan holds all turn
  - the rule for being alone
  - called enemies join at the right
  - one called in mid-turn shows no move
  - never more than five alive
  - a dead enemy won't act
  - a setup brings at most five enemies
  - a killing blow wakes no hurt
- **`Chapter12DataTests.cpp`, 4 of 6:** the upper caves only cycle; chances and rules load; a chance can't share a move's id; a rule needs a known condition and move.

## Fail (5), all different rules
1. **"Below half means below it, and the pattern waits for a rule".** Only the last check fails: after the rule's move, ours plans `jab` where the book's expects `bite`.
   - In the book's game, a rule's move goes in before the pattern's next step, and the pattern then carries on where it was. In ours, the rule's move takes that step's turn and the pattern goes on past it.
   - **The design leaves it open.** Ours follows our `Fight.h`, and our own contract test "A rule's move takes its turn in the pattern, which then goes on" pins it.
   - This is the only difference our real data runs into. When the Tunnel Worm's below-half rule acts on a burrow turn, ours skips the burrow; the book's would crush and then burrow. The Worm was tuned under our rule.
2. **"Half an odd health rounds down, as every half does".** At 12 of 25 health, ours plans `cower` where the book's expects `jab`. The test's second failed check follows from the first.
   - Ours counts as below half when twice the health is less than the most. The book's game counts health below half the most, rounded down.
   - **By `DESIGN.md`, the book's is right.** "Halves rounded down" makes half of 25 equal 12, and 12 isn't below 12; ours in effect compares with 12.5.
   - Our `DATA.md`, `Enemy.h` and `Fight.h` all define it our way, so it's our contract that departs from the design. Under the standing orders I've left it alone; that one is for you.
   - No current enemy is affected (the Worm's 30 health is even), and none of our contract tests tries an odd health.
3. **"The last enemy's death ends the fight before anything answers".** As the last Drip Bat dies, ours heals the hero 3 through the test's Trophy find: 41 health, against the book's 38.
   - Ours has an enemy-died moment after every death, the last one too, and the fight is won once that step is done. The book's has no such moment for the last enemy.
   - **The design leaves it open.** None of our contract tests covers the last-enemy case, and no find or Gear in our data acts when an enemy dies.
4. **"A chance needs two picks, each a move with a weight of 1 to 99".** Two of its six checks fail, because ours loads a chance with one pick, and a weight of 100.
   - The book's needs two picks and weights from 1 to 99. Our `DATA.md` allows one pick and weights up to 999, the cap on every number in our data, and our contract tests pin both.
   - **The design leaves both open.**
5. **"Only an enemy can call enemies in, and only ones the data has".** The third check fails, because ours loads a card that calls an enemy in.
   - The book's allows calling only in an enemy's move or trigger. Ours allows it anywhere, and our contract tests load and play cards and finds that call.
   - **The design leaves it open:** its fixed list of effects includes calling enemies in, but doesn't say who may.

## Tuned numbers
No ported test pins the Tunnel Worm's or Swarm Mother's numbers. The book's tests build their own enemies in code. The only real enemies they use are the Pale Crawler and the Drip Bat (10 health, Swoop 3, +2 Might when the other dies), plus the starting deck. All of those are the design's own numbers and match ours, so no failure comes from our tuning.

## What I changed
- **In `Chapter12Tests.cpp`:**
  - `pointsOf(statuses, Status::Might)` became `statuses[Status::Might]`: a different name.
  - `firstFight()` became `firstFight(42)`: a different convention. The book's first fight uses seed 42, ours seed 7.
  - `Choice::play(0)` became `Choice::play(0, NO_TARGET)`: a different convention, since our `play()` has no default target.
  - `arrived->id == "drip_bat"` now checks that the View's enemy at `arrived->who` is a Drip Bat: a different convention. Our Arrived event gives only the place and the health, and the View says who is there.
- **In `Chapter12DataTests.cpp`, only the JSON changed:**
  - The files are lists rather than objects holding one, and damage and guard name their targets: both different conventions.
  - `"dark"` became `"in_dark"`: a different name.
  - Every pick's `"weight"` is written out, since ours requires it: a different convention. This makes each check pass or fail on what it's testing, not on a missing weight.
- **`findChance()`:** the book's rules have this function and ours don't. I wrote it in `tests/book/TestHelpers` (a name difference, not a rule).
- **Build and docs:** both files are added to `book_tests` in `tests/CMakeLists.txt`. `AGENTS.md` now lists Chapter 12 and notes that the take-back tests in `Chapter12UndoTests.cpp` were left out.

One caveat: in "Chances and rules load from the JSON", the book's test checks that a left-out weight comes to 1. Ours has no default, so that one check now only reads a written 1. I followed the Chapter 11 port, which did the same for written-out targets; say if you'd rather mark that check not comparable.

## How to check
Build as `AGENTS.md` shows, then run `ctest --preset windows-debug`. To see just these 22, run `.\out\build\windows-debug\book_tests.exe --source-file=*Chapter12*`. `AGENTS.md` doesn't mention the five failures yet. Once you've decided each one, by taking the book's rule (as with Gear in Chapter 11) or by marking it (as with Chapter 7's expected failure), I can record it.

Files are in `C:\LCPPBBG\WITH AI\pilot\`:
- `tests\book\Chapter12Tests.cpp` (new)
- `tests\book\Chapter12DataTests.cpp` (new)
- `tests\book\TestHelpers.h`
- `tests\book\TestHelpers.cpp`
- `tests\CMakeLists.txt`
- `AGENTS.md`

## The Decisions, and the Marking



The lead took the first build's rule on two of the five, halves rounding down and a chance needing two picks weighted 1 to 99, and had the builder change our contract to match (`followup-3.md`). The other three stay as our game has them: a rule's move takes its turn in the pattern, the last enemy's death wakes what answers it, and a card may call enemies in. The same instance then marked each of those three tests `expected_failures(1)`, with the reason above it, and recorded all five outcomes in `AGENTS.md` (13 more tool uses, about 3 minutes; the session came to 316,926 tokens). CTest passed all four of its checks again.

Committed as `fd198fc`, "The first build's Chapter 12 tests, as a second check", after the two adopted rules (`f380fe9`).
