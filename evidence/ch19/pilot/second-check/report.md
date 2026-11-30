# The Second Check's Report, Chapters 16 and 20

26 November 2026. A fresh instance, from `brief.md`, in `pilot-run` on the branch `run`. The harness's counters: 103 tool uses, about 32 minutes and 370,268 tokens. What it said, word for word:

---

I've copied all five of the book's test files into `tests/book` and they build and run. Of the book's 50 new tests, **39 pass, 8 fail as expected and 3 are skipped**. `.\check.ps1` did not pass, though not because of this work. It stops at `tests.exe` in `windows-debug`, where 4 test cases in `tests/contracts/Chapter21ListTests.cpp` fail. That file came in with the branch's last commit (69d88c8, Chapter 21's contract), and those tests are waiting for the code they describe. I didn't touch `tests.exe`'s sources or `src`.

So I ran the standing orders' check for when `check.ps1` can't pass. All three presets build. All 9 machine checks pass in each. `book_tests.exe` passes in debug, release and asan: 186 test cases, 4 skipped (the 3 new ones plus the earlier Chapter 11 one), and its 14 failed assertions are exactly the expected ones. Nothing is committed.

| File | Tests | Pass | Expected failures | Skipped |
|---|---|---|---|---|
| `Chapter16MapTests.cpp` | 11 | 11 | 0 | 0 |
| `Chapter16RunTests.cpp` | 13 | 11 | 0 | 2 |
| `Chapter16PlaceTests.cpp` | 13 | 8 | 4 | 1 |
| `Chapter16DataTests.cpp` | 8 | 6 | 2 | 0 |
| `Chapter20SoundTests.cpp` | 5 | 3 | 2 | 0 |

**Different rules (marked `expected_failures`)**
- **"A camp's trim raises the lamp's level by 1, up to 10"** (fails once): the book refuses a trim at 10; ours allows it and it raises nothing. The design leaves it open.
- **"A cache gives a find the hero hasn't got, or silver for all"** (once): when the hero has every find, the book gives 50 silver; ours gives nothing. The design leaves it open ("Cache: one find").
- **"The map shows each place's kind only as far as the light reaches"** (once): ours always shows the boss's kind, and the book hides it below the lamplight. The book is right by the design's words ("deeper places show as passages with no type"). Showing the boss hides nothing, though, since it's always at the bottom.
- **"Reaching a place wakes a find's place_entered trigger"** (once): ours never wakes `place_entered` in a run yet. The book is right by the design, whose fixed list of moments includes "you arrive at a place".
- **"A discovery needs two or three options that the format knows"** (once): ours accepts an option whose `pick_card` comes before another outcome, and the book refuses it. The design leaves it open.
- **"The run's tuning loads, and what it leaves out keeps the design's"** (twice): with nothing written, ours uses 10 for the rare cards' weight and 12 for the camps' weight, where the book uses 3 and 13. These are placeholder numbers, which the design leaves to the tuning.
- **"In the Dark only the base plays, and more quietly than in the Dim"** (once): ours plays the base at its own level at every Light, and the book lowers it in the Dark. The design leaves it open: both make the Dark nearly silent.
- **"The lamp hisses while it's lit, and flickers only in the Dim"** (twice, at 2 and 3 Light): the book's lamp flickers more often as the Light falls; ours waits 2.5 to 6 seconds at every Light in the Dim. The design leaves it open.

I've marked each with its real number of failures, not always 1, because doctest counts failed checks.

**Not comparable (marked `skip()`)**
- **"A run allows no take-backs, though its fight on its own would"**: our Run has no `canTakeBack()` or `takeBack()`, and its fight refuses every take-back itself.
- **"A run needs a fight and a hard fight in each zone, and a boss"**: our rules have no check of a whole catalog. `checkRunSetup()` checks one setup's map, and the loader is what checks `encounters.json` is complete.
- **"A discovery's choice of a card waits for the caver to make it"**: ours takes the card with the option in one choice, so no phase waits for it.

Their bodies are kept, translated, with lines that have nothing in our game left as comments. Run with `--no-skip`, the first fails on the fight's refusal, the third at its second option, and the second happens to pass because seed 1's map has a hard fight in the deep.

**Different names:** `Zone::Middle`→`Flooded`, `HARD_FROM`→`FIRST_HARD_LEVEL`, the phases `Path`/`Over`→`Map`/`Won`/`Lost`, `Entered`/`HealthLost`→`Moved`/`HealthChanged`, `pick`→`takeCard` (rewards) or `option` (discoveries), `skip`→`skipCards`, `remove`→`leaveCard`, `leave`→`moveOn`, `RemoveCard`→`LeaveCard`, `cardsOffered`→`offer`, `removedHere`→`stock.left`, and the tuning fields `startingLamp`/`removePrice`/`placeWeights`/`rareOdds`→`lamp`/`leavePrice`/`places`/`rarities.rare`. Also `LAYERS`→`LAYER_COUNT`, `checkRun`→`checkRunSetup`, `expeditionLog()`→`RunEndScreen::logLines()`, and the member forms of `toText`/`fromText`.

**Different conventions:**
- **Map and path:** our `makeMap()` needs a catalog. Our Path names a column, not a place in the map's list, and our map always has all 12 levels, so the book's short test map `line()` sits just above the boss with the hero starting above it.
- **Setup and run state:** what the hero brings is in our setup, not the tuning. Our finds keep a broken one, marked broken. Our trader marks wares sold instead of removing them. Our View has no `optionsOpen`, so the run is asked instead.
- **Events and records:** our `LampChanged` carries the change, not the new level. The record's text layout differs.
- **Data format:** our JSON files are lists, not wrapped objects, and write out every target.
- **Sound:** a layer that plays counts as volume 100. The flicker gap counts as our average wait between flickers.

**Judgement calls you may want to look at:**
- **Book's placeholder numbers:** the book's `runTuning()` helper, as rewritten here, gives our tuning the book's own placeholder numbers: prices 50/75/150, find 150, leaving a card 75, starting silver 0. Without that, several tests would fail on placeholder numbers alone rather than on any rule.
- **Encounters and option texts:** our loader refuses `encounters.json` without every zone's fight and hard fight and a boss, and needs an option's numbers in its text. Strictly those are rules, but I treated them like the Chapter 12 weights precedent. I added a full set of rat encounters after each test's own, and put the numbers into the option texts, so each test is refused, or not, for what it checks. Without that, "Encounters load" would fail at its first check, and two of the refusal tests would pass for the wrong reason.
- **A pass that's partly vacuous:** "The run's tuning refuses odds that aren't out of 100, and more" passes, but two of its seven fields, `commonOdds` and `fightSilverLeast`, don't exist in ours. Our loader refuses them as unknown fields, not for the book's reasons.

Besides the five copied test files, I extended `tests/book/TestHelpers.h`/`.cpp` (the run helpers), added `tests/book/SoundHelpers.h`/`.cpp`, and changed `tests/CMakeLists.txt`. `book_tests` now has the new files, links the screen and sound parts, and gets the SDL DLLs copied next to it like `tests.exe`. `AGENTS.md`'s paragraphs on the book's tests are brought up to date, with a paragraph each for Chapters 16 and 20. I left the out-of-date "Who Owns What" section alone.

To check it yourself, run `.\out\build\windows-debug\book_tests.exe`. Add `--source-file=*Chapter16*` or `--source-file=*Chapter20*` to run one chapter's.
