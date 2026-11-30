# The Builder's Report, Chapter 8

19 November 2026. A fresh Claude instance (Claude Opus 5.5, as a Claude Code subagent), given only the book's game with Chapter 8's contract committed as `cec4f87`, its standing orders, and the brief in `brief.md`, word for word. The brief is the first build's, changed only where the new contract needed it: the contract writer had written the data files, so the first build's first task, writing them, became taking out the code that made them. The harness's counters at its hand-back stood at 179 tool uses, 486,882 tokens and 2,123,758 ms, about 35 minutes. What it said, word for word:

---

Chapter 8's job is done and not committed. Every test passes in both the Debug and Release builds with no warnings: all 117 contract tests (Chapters 5 to 8), the book's tests with their one expected failure, and the include check. The golden record still replays to its saved hash, `a3e1d7c3cb4d6575`.

## What I changed

- **Rules:** I took out the code that made Pick Swing, Brace, Trim the Wick, the Pale Crawler and the starting deck. `rules::starterFight()` now takes the foe (`Foe::PaleCrawler` or `Foe::DripBats`, short names `crawler` and `bats`) and gets the deck and health from the data.
- **Content (new, `src\content\`):** the loader behind `Load.h`, using nlohmann/json. It catches fields named twice and gets the exact line where reading stopped. It checks every rule in DATA.md with its exact wording, and makes the fingerprint. I added one small public header, `content\ProblemText.h`, which writes a problem as one line for the game and the runner.
- **Game:** it loads `data\` when it starts. If there are problems, it lists them all in place of a fight. The list scrolls with the mouse wheel and the arrow keys when it's long, and Escape closes the game. Otherwise it opens on "Choose a fight", with buttons for the Pale Crawler and 2 Drip Bats; the names come from the data. Records are now saved as `saves\crawler-<seed>.txt` or `saves\bats-<seed>.txt`.
- **Runner:** it loads `data\`, prints every problem and stops if there are any, and takes an optional foe: `runner bats`, or `runner replay <record> bats`.
- **AGENTS.md:** updated with where the data comes from, how the game starts, and how to replay a record of the Drip Bats fight.

To see the game's screens without opening a window, I drew them to pictures with a throwaway program in `out\` and have since deleted it. The pictures showed the choice, both fights, a lost fight with its record saved, the way back to the choice, and the problem list scrolling. The runner replayed a record of the Drip Bats fight that the game had saved.

## How to check

1. Build and run `ctest`, as AGENTS.md shows.
2. Start the game and play each fight. When one ends, New Fight takes you back to the choice.
3. Break a data file, say Brace's cost to `-1` in `data\cards.json`, then start the game and run the runner. Both list the problem, and there's no need to build first. Put it back with `git checkout -- data/cards.json`.
4. After a Drip Bats fight, run `runner.exe replay out\build\windows-debug\saves\bats-<seed>.txt bats`.

## Decisions for you

1. **A record doesn't say which fight it's from.** `Record.h` is a shared header, so I left it alone and put the foe in the file name, and the runner is told the foe after the record. If you forget it, the runner says so. I recommend letting the record say which fight it was when Chapter 16 adds "how the run began" to it. Do it now instead? Yes or no.
2. **Where the data comes from.** The game and the runner read `data\` through a path CMake builds in, as the tests already do, so there's no copy to go out of date. The catch is that a built game only runs while the project folder is where it was built, so shipping in Chapter 29 will need its own copy. I recommend keeping this until then. Yes or no?
3. **New Fight goes back to the choice** rather than starting the same fight again with a new seed. Keep it? Yes or no.

One small edge: a number too big for nlohmann/json to read, such as `1e400`, is reported as "isn't valid JSON". nlohmann/json's own error for that names no line, so the loader gives the line where reading stopped.

The content part is in `C:\LCPPBBG\WITH AI\pilot\src\content\`; the game's new screen is `C:\LCPPBBG\WITH AI\pilot\src\game\ProblemList.cpp`.
