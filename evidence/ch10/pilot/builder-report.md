# The Builder's Report, Chapter 10

19 November 2026. A fresh Claude instance (Claude Opus 5.5, as a Claude Code subagent), given the book's game with Chapter 9's fixes committed as `1d45122`, its standing orders, and the brief in `brief.md`, word for word. The first build's two jobs for this chapter didn't apply: the runner here is 350 lines, far from the limit, and the contract writer had already capped the data's numbers. So this job came from Chapter 9's review, which found the content part at 1,818 lines against the architecture's 1,000. The harness's counters at its hand-back stood at 124 tool uses, 440,026 tokens and 2,770,306 ms, about 46 minutes. What it said, word for word:

---

I've made `content` smaller and simpler without changing what it does. It went from 1,818 lines to 1,588, 13% smaller (1,384 to 1,182 without blank lines and comments, 15%). Every test passes unchanged in Debug and Release, and an extra check shows the loader still says exactly the same things about good and bad data. Nothing is committed, and only nine files in `C:\LCPPBBG\WITH AI\pilot\src\content\` changed.

| File | Before | After |
|---|---|---|
| `Cards.cpp` | 198 | 116 |
| `Enemies.cpp` | 245 | 147 |
| `Json.cpp` | 252 | 204 |
| `TuningFile.cpp` | 51 | 34 |
| `Load.cpp` | 146 | 139 |
| `Effects.cpp` | 127 | 131 |
| `Fields.cpp` | 258 | 268 |
| `Fields.h` | 126 | 134 |
| `Read.h` | 39 | 39 |

`Load.h`, `ProblemText.h/.cpp`, `Json.h`, `Words.h` and `Fingerprint.h/.cpp` are untouched.

**What I changed, and why**
1. **Readers always return what they read.** `readCard()`, `readMove()`, `readEnemy()` and `readEffect()` used to count their notes and return nothing when anything was wrong, and every caller had to check. `load()` already empties the catalog when there's any problem, so an entry with problems can go in too and nobody outside can tell. That removed the counting and the checks; `Read.h` explains it.
2. **Each repeated job now lives in one place:**
   - `ObjectReader::isObject()` gives "must be an object, not …", which was written out four times.
   - `ObjectReader::id()` reads the id and gives "an earlier card/enemy/move has the same id", which was written out three times.
   - `ObjectReader::list()` now gives the "at least one" problems, which were three separate checks.
   - `ObjectReader::ids()` reads a pattern or the starting deck and checks each id against the moves' or cards' ids as written. It replaces `checkNames()`, `writtenId()` and two loops. `readTuning()` now gets cards.json's list instead of a set built in `load()`.
   - `readEffects()` reads a card's or a move's effects (two copies before). `readEffect()` is now private to `Effects.cpp`.
   - `usableId()` replaces `isId()`, `entryName()` and `moveName()`.
   - `addProblems()` turns an entry's notes into problems, fields named twice first. It replaces `repeatNotes()` and three loops.
   - `parseFile()` now checks each file's shape too, replacing three if/else pairs in `load()`.
   - `times` is read with `number()`, which gives the same words.
3. **`checkText()`** finds the text's numbers with `find_first_of()`, which retires `TextNumber`, `isDigit()`, `numbersIn()` and a second set.
4. **`Json.cpp`**: each function in the JSON builder is written once, inside the class, with its comment. That retires `take()` and three members. One side effect: when the text isn't JSON, the parse result now holds whatever was read before it stopped. Nothing reads it then.

**How I checked**
- `ctest` passes all four in Debug and Release with `/W4 /WX`. All lines are 80 characters or fewer.
- The real data's fingerprint is `5b6ab323b5a18bd5` before and after, through both `loadText()` and `loadFolder()`.
- The runner still replays the golden record to `a3e1d7c3cb4d6575`, and the game starts unseen and silent and keeps running.
- I built a side-by-side check in `C:\LCPPBBG\WITH AI\pilot\out\content-check\`, which git ignores. It runs the old and new `content` on 175,881 versions of the data:
  - the real files and the tests' own data;
  - every value replaced with good and bad values;
  - fields missing, renamed, added or named twice, and entries copied or swapped;
  - random mixes, some with Windows line ends or a byte order mark;
  - every one-character edit of the real files;
  - missing, empty and partial folders.

  It compares every problem in order, the tuning, the fingerprint and the catalog. The outputs are identical in Release and Debug, and they include every problem listed in `docs/DATA.md`. To rerun it, use `.\out\content-check\run.ps1` in your developer PowerShell in the pilot folder (about 30 seconds), or add `-Type Debug` (about 7 minutes).

**What I left as it is**
- **The JSON builder stays.** nlohmann/json's own `parse()` can spot fields named twice. But for a number too big for it to hold, such as `1e400`, it doesn't say where reading stopped, and the problem must give the line.
- **`readCards()` and `readEnemies()` keep a short loop each.** A shared loop would need a template and a lambda, which is less plain. It may be worth it once finds.json arrives.
- **A field name containing a NUL character is cut short at the NUL** in the problem's words, so it reads `"" isn't a field of a card`. My first version changed this by accident, the check caught it, and I put it back. `docs/DATA.md` would have the whole name, so whether to fix it is your call.
- **The two `quoted()` helpers with one name** (finding 5 in `docs/reviews/3bc97c5.md`) are still there.
- **1,588 is still well over the 1,000 that `docs/ARCHITECTURE.md` gives.** Most of what's left is the rules and exact words in `docs/DATA.md`, plus the JSON builder (about 200 lines) and the fingerprint. I'd raise the estimate rather than cut further; I didn't touch `ARCHITECTURE.md`, since it's yours. `AGENTS.md` is unchanged too.
