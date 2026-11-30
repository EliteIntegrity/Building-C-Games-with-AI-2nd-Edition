# The Contract Writer's Report, Chapter 8

19 November 2026. A fresh Claude instance (Claude Opus 5.5, as a Claude Code subagent), given only the book's game as Chapter 7 left it (`fb89bd1`), read-only access to the library the brief hands over, its standing orders, and the brief in `contract-brief.md`, word for word. On this computer, the folder the brief calls `contracts/third_party/nlohmann` is `contracts\third_party\nlohmann`, and the instance was told so. The harness's counters at its hand-back stood at 102 tool uses, 512,554 tokens and 3,008,612 ms, about 50 minutes. What it said, word for word:

---

I've written the Chapter 8 contract, with no code behind its headers. Nothing is committed. I checked it against a throwaway loader in a copy in my scratchpad, not in the pilot:

- **Build:** everything compiled with `/W4 /WX`.
- **Tests:** CTest passed, with 117 test cases and 4,073 assertions in `tests.exe`, plus `book_tests` and the include check.
- **Golden record:** it replays to `a3e1d7c3cb4d6575` with every card loaded from JSON.
- **Breaking the loader:** I broke it 12 typical ways (gear accepted, numbers cut down to fit an int, only the first problem reported, gaps in the fingerprint, comments allowed, half-loaded content handed over, and others). A test caught every one.

The pilot itself won't build until the builder's part is done: `StarterFight.cpp`, the game and the runner still call the removed functions, and there's no content library yet. The include check already passes on it.

To check: `git status` and `git diff` in the pilot, read `docs/DATA.md`, and run `cmake "-DROOT=C:/LCPPBBG/WITH AI/pilot" -P tests/CheckIncludes.cmake`.

## What I wrote
- **The library:** nlohmann/json 3.12.0 is copied byte for byte into `third_party/nlohmann`, with its license.
- **`src/content/Load.h`:** `Tuning`, `Problem`, `Content`, `loadFolder(std::filesystem::path)` and `loadText(cards, enemies, tuning)`.
- **`docs/DATA.md`:** every file, field and range, every rule a loader checks, the order problems come in, the fingerprint's properties, and the exact words of every problem.
- **The data files:** the three starting cards, the Pale Crawler (Bite before Hunker, which the golden hash depends on), the Drip Bat (10 health, a Swoop of 3, ids `drip_bat` and `swoop`), and `tuning.json` with 50 health and the 4/4/2 deck.
- **Tests:** six new files in `tests/contracts`: `Chapter08Tests.cpp`, `Chapter08FileTests.cpp`, `Chapter08CardTests.cpp`, `Chapter08EffectTests.cpp`, `Chapter08EnemyTests.cpp` and `Chapter08FingerprintTests.cpp`. New helpers in `DataHelpers.h`/`.cpp` provide `starterCatalog()` and `starterDeck()` from `data/`, so no earlier test file changed.
- **Wiring:** `tests/CMakeLists.txt` links `content` and defines `DATA_DIR` for both test programs. `Catalog.h` loses the two functions.

## What I chose that the brief didn't say
- **Shape:** cards and enemies are top-level lists. `times` may be left out, meaning 1. Only damage and Guard take a `target`, and the loader aims the other effects at `self`. A move's effects can't aim at `chosen`.
- **What's refused:** `gear` until Chapter 11, numbers above 999, Light outside 0 to 10, and amounts that could never do anything. Plain JSON only: no comments, no trailing commas, a byte order mark allowed. Fields the format doesn't name, or name twice, are refused.
- **A card's text:** the architecture's text check, made a loader rule with my own definition. Every number in the text must be an effect's amount (sign ignored) or times, or 1. Every amount except 1 must be in the text.
- **A move's kind:** it must match its effects (damage makes an attack), since the Dim shows only the kind.
- **Problems:** an entry with no usable id is named by its place, as `#3`. Problems in `tuning.json` have an empty entry. Problems come file by file, then entry by entry; within an entry the order is the code's. Rules are listed so one mistake isn't reported twice.
- **When anything is wrong:** the catalog and tuning come back empty and the fingerprint is 0.
- **The fingerprint:** taken from what was loaded, not the raw text. So the order of fields or entries, and a written-out `times` of 1, don't change it.
- **Bad-data tests:** they put Test Card or Test Enemy first in the real files, so they keep working as Chapter 18 grows the data.

## What I left for the builder
- The loader in `src/content`, its `CMakeLists.txt` with a `content` library and a header-only target for nlohmann, and `add_subdirectory` at the top level.
- Removing the two functions' definitions from `Catalog.cpp`, and reworking `starterFight()`, which used `starterDeck()`. The game and runner must then load the data, show every problem and stop, and still make the same first fight so records replay.
- Where the programs find `data/` when they run, the runner's option to load another folder, and the build notes in `AGENTS.md`.

## Decisions for you
1. **`Hash.h` becomes a shared header.** "The rules' own hash" means `content` must include it, and the include check didn't allow that. I added it, and updated `AGENTS.md` and `ARCHITECTURE.md` to match. I recommend keeping this. Yes or no?
2. **`MAX_LIGHT` moves from `View.h` to `Effect.h`.** The loader needs it to check Light amounts, and `content` can't include the View. Nothing else changes, because `View.h` still gets it through its includes. The alternative is hard-coding 10 in the loader. I recommend the move. Yes or no?
3. **The fingerprint can't go into the record yet.** `Record.h` still says "Chapter 8 adds a fingerprint of the data files to it", but Chapter 7's tests fix the record's text and version. I left that comment alone, since it's a shared header. I recommend adding the fingerprint with the run's record in Chapter 16 and fixing the comment now. Yes or no?
4. **The lamp's starting level of 6 isn't in `tuning.json`.** You named two fields, and earlier tests rely on `FightSetup`'s defaults of 50 health and 6 Light. I recommend leaving it for Chapter 16's run. Yes or no?

Two smaller points: the text check's exact meaning is my own and may want tightening, and the tests reserve the ids `test_card`, `second_card` and `test_enemy`.

The throwaway loader is at `<scratchpad>\ch8check\src\content\Load.cpp`, for reference only.
