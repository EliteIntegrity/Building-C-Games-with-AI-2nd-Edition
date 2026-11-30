# The Words Builder's Report, Chapter 28's Evening

28 November 2026. A fresh builder, from `evening-brief.md`, in `pilot-words` on the branch `words`, one of three at once. The harness's counters: 214 tool uses, about 54 minutes and 434,515 tokens. What it said, word for word:

---

`.\check.ps1` said: **"check.ps1 FAILED: the windows-debug preset failed, as shown above, and nothing after it was run."** In that preset, 14 of the 15 CTest entries passed. The one that failed was `tests`: 768 of 780 cases passed and 12 failed. All 12 are other builders' contract cases. Every case for what a player is told now passes, on Windows and in Node.

## Which failures wait for another builder
- **Journal builder, 7 cases in `Chapter28Tests.cpp`:** `Journal.cpp`, `Moves.cpp` and `JournalScreen.cpp` are still stand-ins. "A move's tip says what it does once the journal has seen it" needs both of us. My half is in place: `words::intentionWords()` ends with a space and `moveWords()` when `hasSeen()` is true.
- **Bot builder, 5 cases in `Chapter28BotTests.cpp`:** the bot's ready, lean and camp rules.

Since `check.ps1` stops at the first preset, I ran the other presets by hand, as the contract-job loop in AGENTS.md does:
- **windows-release and windows-asan:** both build, and each passes 13 of 13 checks.
- **web:** it builds, and 19 of its 20 checks pass. The one that fails is `tests` in Node, with the same 12 cases.
- **Debug:** `book_tests` and `canvas_tests` pass.
- **ASan:** my 61 cases pass with no errors.
- **Housekeeping:** the map is written again and the docs check passes. Nothing is staged or committed, and the full log is in `out\check-words.txt`.

## What I built
- **The rules:** every LightChanged now carries its by and id. A card, find or piece of Gear gives HERO and its id. An enemy's move gives its place and the move's id, and its own trigger gives its place with no id. The lamp burning down gives HERO with no id. These stay out of the hash, so every golden record still passes.
- **The words part:** `Told.cpp` now has the bands, the band labels, what changed the Light, and the mends. `Words.cpp` gives the bands as the lamp tip's second sentence, and has the journal ending above. A new private header, `Naming.h`/`.cpp`, holds the naming helpers both files share.
- **The screens:**
  - The card table's tips are all the words part's.
  - `keepJournal()` is wired from `FightScreen` through to the card table.
  - The bar shows "Dark 0 · Dim 1-3 · Bright 4-10" under the Light and pips, with the band the Light is in lit.
  - While a LightChanged's beat plays, its words show in a tip-style box below the lamp.
  - The log's entry for a Light change is its words.
  - The map's labels and the run screens' names come through the words part.
  - At the camp, each card that can be mended shows its mended form's text in full, with "To X+" under it.
- **The runner's show:** `ShowWords.h`/`.cpp` are deleted, so the show copies no words. Under the lamp it lists "What changed the Light in your last choice:" with one line per change. Each Mend choice says what the mend makes. Its intentions are said with a journal built from the record's own fights, choice by choice; that part only takes effect once the journal builder's code is in.
- **My tests:** 8 new cases in `ToldTests.cpp` and one in `ShowTests.cpp`. `ShowTests` now holds the show's words to the table's tips with the same journal.

## What I'd like decided
1. **`src/screen/EnemyName.h` couldn't go.** `docs/DECISIONS.md` line 187 names `src/screen/EnemyName.h` in code font, so deleting it fails the docs check. So I deleted `EnemyName.cpp` and kept the header as just two lines that pull in `words::enemyName` and `words::theEnemy`. If you edit line 187, I can delete the header and point the screens straight at `words::`.
2. **The Light's words show for only 450 ms,** which is the LightChanged beat's length. That's too fast to read a sentence. Shall I hold them until the next Light change or the end of the playing out?
3. **The camp draws its own mend page.** The deck picker is the journal builder's file, and its cards (158 × 112) can't fit the longest mended texts. So the camp draws each card itself in the picker's layout, and learns which card each button is by clicking a copy of the picker. The 22 mended texts that need four lines are set 3 px tighter. A small hook in the deck picker (`ButtonScreen.cpp`, the journal builder's file) would be cleaner.
4. **The lamp still says "Light 6, Bright"**, which now repeats the lit label beside it. I kept it so nothing else changed. Dropping the band word is one line, plus one test of mine to change.
5. **The runner's `events` line could print a LightChanged's by and id**, as it does for hits. I left that out of scope.

## Notes for AGENTS.md and docs/
- `AGENTS.md`: the runner and the screens use the words part, and `src/words/Naming.h` is its own non-shared header.
- `HANDOFF.md`: the words builder's part is done.
- `DECISIONS.md` line 187: as in item 1.
