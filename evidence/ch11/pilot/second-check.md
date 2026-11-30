# The Second Check, Chapter 11

19 November 2026. After the book's Chapter 11 was committed as `6b1908a`, a fresh Claude instance was asked to run the first build's Chapter 11 tests against it, with read-only access to `contracts\ch11`. Its brief, word for word, is in the session's record of this chapter, and follows Chapter 8's, with one sentence on the Glowstone's chosen difference. The harness's counters at its hand-back stood at 94 tool uses, 309,346 tokens and 1,047,263 ms, about 17 minutes. What it said, word for word:

---

Our own contract settles the intent: `tests/contracts/Chapter11CardFieldTests.cpp` line 93 checks that Gear "may only have effects, or nothing". So the one failure is a deliberate contract choice, not a slip.

## Chapter 11 book tests: 39 pass, 1 fails, 1 can't be compared

I copied both files into `tests/book`, adapted them, added them to `book_tests`, built and ran them. Nothing is committed.

- **Pass:** all 21 in `Chapter11Tests.cpp`, and 18 of the 20 in `Chapter11DataTests.cpp`.
- **Fails:** "Gear needs a trigger or a perk, and a moment the format knows".
- **Can't be compared:** "An enemy's statuses go to the hero, and its triggers' to itself".
- **CTest:** `tests`, `includes` and `runner` pass. `book_tests` now fails on that one check. I didn't mark it as expected, because which rule to keep is your call.

No book helper was missing, so I added none.

## The failure: a different rule
The first build refuses a Gear card with no triggers and no perks. Ours loads it. The test's second check (an unknown moment) passes.

- `docs/DESIGN.md` leaves it open. It only says Gear stays in play.
- Our `docs/DATA.md` allows it: a Gear card's triggers and perks may be empty. Our contract test checks this on purpose.

My recommendation is to keep our rule and mark the book's test `expected_failures(1)`, the way Chapter 7's is marked. Yes or no?

## The test that can't be compared
It checks where an effect goes when the data leaves its target out. Our format always writes the target, so there's nothing for this test to check. I marked it `doctest::skip()` with a comment. Run with `--no-skip`, it fails only on "target is missing".

## The changes, by kind
Each change has a comment in the file.
- **Different names:**
  - `pointsOf(statuses, s)` is `statuses[s]` here (12 places).
  - In the JSON, `if`, `light`, `when`, `perk` and `to` become `condition`, `conditionAmount`, `moment`, `kind` and `pile`.
- **Different conventions:**
  - Our card numbers start at 0, so `number > 11` became `> 10`.
  - Our FindWoke event names a find by its place, not its id, so the check looks the id up from the place.
  - A broken find stays in our `finds`, marked broken, so `finds.empty()` became `finds.at(0).broken`.
  - Our Intention has no `seen`, so that check became `amount.has_value()`, as in the Chapter 7 copy.
  - The book's `firstFight()` uses seed 42, so it became `firstFight(42)`.
  - Our data files are lists, not objects. They always write out targets, `pile` and `effects` (`"effects": []` for none).
  - Our `survive_once` has no amount, because it always leaves 1 health, as the design says.
  - Our StatusChanged event carries the change, not the new points. That needed no code change, since both are 2 when starting from none.

## Passes to read with care
- **Glowstone:** the test only lets the Light fall to 3, so it can't show the difference you mentioned. The design's "drops to 3" matches ours.
- **Two target checks** now read a target written in the JSON, not a default.
- **Gear with nothing to do:** I gave that card `"effects": []` on purpose. Without it, ours would refuse the card for a missing field, and the test would fail for the wrong reason.
- **The refusal tests:** I printed what the loader reported for each of the 14 loads. Each refusal reports one problem, the one its test is about. The probe is `<scratchpad>\probe\probe.cpp`, outside the repository.

## Differences no test reaches
These come from reading both contracts:
- **Card played:** our CardPlayed moment comes before the card reaches its pile. The first build's comes after.
- **Fight start:** our FightStart comes before the first hand is drawn. The first build's comes after.
- **Card text:** ours also requires every amount above 1 to appear in the card's text.
- **Repeats:** ours allows `times` on any effect. The first build allows it on damage only.

## Files
- `C:\LCPPBBG\WITH AI\pilot\tests\book\Chapter11Tests.cpp` (new)
- `C:\LCPPBBG\WITH AI\pilot\tests\book\Chapter11DataTests.cpp` (new)
- `C:\LCPPBBG\WITH AI\pilot\tests\CMakeLists.txt`: adds the two files to `book_tests`.
- `C:\LCPPBBG\WITH AI\pilot\AGENTS.md`: `book_tests` now covers Chapter 11, plus a note on the skipped test and the failing one.

To check, after the developer shell:
```powershell
cmake --build --preset windows-debug
ctest --preset windows-debug
.\out\build\windows-debug\book_tests.exe --source-file=*Chapter11*
```

The rule was adopted at the second follow-up's word (`followup-2.md`), committed as `f73a6f0`, "Gear needs a trigger or a perk, as the first build's tests found". The second check was then committed as `3eac1cc`, "The first build's Chapter 11 tests, as a second check".
