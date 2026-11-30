# The Evening Contract Writer's Report, Chapter 28

28 November 2026. A fresh contract writer, from `evening-contract-brief.md`, on `pilot`. The harness's counters: 214 tool uses, about 59 minutes and 514,918 tokens. What it said, word for word:

---

`.\check.ps1` failed, which is what a contract job should get. It stopped at the windows-debug preset with "check.ps1 FAILED: the windows-debug preset failed, as shown above, and nothing after it was run." 14 of that preset's 15 CTest entries passed, `book_tests` included. Only `tests` failed: 18 of its 771 cases, all of them Chapter 28's.

I also ran the contract-job loop from `AGENTS.md` and the web preset by hand:
- **Windows:** all three presets build, and each passes 13 of 13 checks.
- **Web:** it builds, and 19 of its 20 checks pass, `book_tests` among them. The one that fails is `tests`, with the same 18 cases as Windows.
- **Nothing is staged or committed.** All throwaway code is out of the tree.
- **Time:** about 3 hours 40 minutes, against your 2.

## Which tests fail, and why
- **Field Journal, 7 cases:** `Journal.cpp`, `Moves.cpp` and `JournalScreen.cpp` are stand-ins that note, say and draw nothing. One of the 7, "a seen move's tip", needs both the journal builder's code and the words builder's.
- **What a player is told, 6 cases:** `Told.cpp` is a stand-in. The rules don't yet give a LightChanged event its "by" and "id", and the log, the card table, the camp and the show aren't changed yet.
- **The bot, 5 cases:** its rules are still Chapter 27's.
- **The one Chapter 28 case that passes** is the include check's, since the new check rule is part of the contract itself.
- **One earlier test changed:** Chapter 14's `tests/contracts/PartCheck.cpp` and `PartCheck.h` now let a LightChanged carry a by and an id (but no parts). Without that change every fight test failed once those fields were set. It passes either way.

## How I proved it
- **Throwaway code:** with it in place, all 19 new cases passed. Over the whole program only 5 earlier tests failed, and each is one a builder must redo: the golden batch and `BotGearTests` for the bot builder, and three `ShowTests` for the words builder (the show's Light words gained the bands before the card table's tips did).
- **Planted mistakes:** I planted 18, one per targeted case, and all 18 were caught. Two were caught only after I tightened their tests.
- A copy of the throwaway code is in `<scratchpad>\throwaway`.

## What I wrote
- **New contract documents:** `docs/JOURNAL.md` and `docs/WORDS.md`.
- **`docs/BOT.md`:** the bot's changes.
- **New shared headers:** `src/words/Words.h` and `src/words/Journal.h`, in a new words part.
- **Changed shared headers:**
  - `Event.h` and `Fight.h` (LightChanged's by and id).
  - `View.h`, which now holds the turn's starting Stamina (`STAMINA_PER_TURN`, moved from `Fight.h`).
  - `Bot.h`, comments only.
- **Tests:** `tests/contracts/Chapter28Tests.cpp`, `Chapter28TellTests.cpp`, `Chapter28BotTests.cpp` and `Chapter28Helpers.h/.cpp`.
- **Stand-ins:**
  - `src/words/Words.cpp` is today's show words moved over word for word, so neither builder's tree regresses.
  - `Told.cpp`, `Moves.cpp`, `Journal.cpp` and `src/screen/run/JournalScreen.h/.cpp` say and draw nothing yet.
  - `FightScreen::keepJournal()` is how the game hands the card table its journal; it does nothing yet.
  - Three empty builder test files, so no one has to touch `tests/CMakeLists.txt`.
- **Wiring:** the build files, the include check, `SharedHeaders.cmake` and `CheckContracts.cmake`. The hash list and the map are written again.
- **Documents:** `AGENTS.md` gains the words part in its table and the owners table, trimmed to 200 lines. `HANDOFF.md` is 100 lines. I also updated `ARCHITECTURE.md`, `DESIGN.md`, `DOCS.md` and `PLATFORM.md`.

## What I chose that the brief didn't say
1. **One new part, `src/words`,** holds both the shared words and the Field Journal. It may use the rules' Views, Choice, Event and catalog, but no front (Fight or Run). The screens, runner, game and tests may use it; the bot may not.
2. **The journal lives in `settings.txt`,** after the volumes, on every device, so the browser still keeps only its two saves. Each enemy met is a `met <enemy>` line and each move seen a `seen <enemy> <move>` line. An older save reads as an empty journal, and an id the data no longer has is kept but not shown.
3. **When things count:** an enemy is met once it's in any fight View. A move is seen only when its enemy makes it while the screen named that move (in the Bright, or in the Dim with the Canary Cage or Ear Trumpet), so what the lamp hides stays hidden. Practice fights count too.
4. **Journal screen:** in `screen/run`, one entry a page in the order met, with Previous, Next and Back buttons, opened from a "Field Journal" button on the title. A seen move's tip ends with that move's words.
5. **Light words:** a LightChanged by the hero with no id is the lamp burning down, and its words are "The lamp burns down by 1, as your turn starts." Every other change has fixed words too. The bands show as "Bright 4-10", "Dim 1-3" and "Dark 0" beside the Light. The show lists the last choice's Light changes and each mend's result.
6. **The bot keeps its ten names and their order,** so Chapter 26's tests pass unchanged:
   - **ready** now also plays a card for the Light (at Light 4 or below), to put the lamp out for a Dark card it can still afford, and to draw.
   - **lean** takes only Gear with a start-of-turn trigger.
   - **camp** mends the rarest, then dearest, card that isn't a starting card, else trims the lamp.

## What each builder owns
- **Journal builder:** `Journal.cpp` and `Moves.cpp`, the game (`src/game`), the title, the journal screen, saving the settings, and `tests/screen/run`.
- **Words builder:** the rest of `src/words`, the rules, the runner, the card table and the debug screens, the camp and map screens, removing the show's copied words, and the `ShowTests`.
- **Bot builder:** `src/bot`, the bot's own tests, and the golden batch.
- **Round 3's builder** owns no files.

## What I couldn't settle
- **Untested, specified only:**
  - the card table showing why the Light changed as each change plays out;
  - the title's button, which needs a new kind of title choice that would break the game's switches until the journal builder adds it;
  - the show's journal built from its own record;
  - the game's saving, which only a person can check.
- **Round 3's proposals use the long job's numbers from the old bot.** The new rules will move them, and the bot's effect on the balance is unmeasured, so you may want to judge them again before acting.
- **`moveWords()` wording:** the exact sentences are left to its builder. The test checks only that they hold every number the move's effects hold.
- **`Fight.h` is at exactly 500 lines,** the limit.
- **Each builder regenerates `docs/MAP.md`,** so it needs regenerating once more as you merge.
- **I may have seen a line of the first build's answer.** A search for "Field Journal" across the evidence folder surfaced lines from `ch28\evening`, the first build's own evening. I didn't open those files, but one line showed a save format like mine (`met …` / `seen …`).
