# The Builder's Report, Chapter 14

19 November 2026. A fresh Claude instance (Claude Opus 5.5, as a Claude Code subagent), given the book's game with Chapter 14's contract committed as `3d0e7b7`, its standing orders, and the first build's own Chapter 14 brief, unchanged, which it read from `brief.md`, word for word. The harness's counters at its hand-back stood at 250 tool uses, 634,009 tokens and 2,567,501 ms, about 43 minutes. What it said, word for word:

---

All three parts of the brief are done, and `.\check.ps1` passes for all three presets. Nothing is committed, and no contract file or shared header was changed.

**1. Every test passes.** `tests.exe` passes all 340 tests. `book_tests.exe` passes with only its usual expected failures. The golden records still replay to their old hashes, so `RULES_VERSION` stays at 2.
- Every hit, Bleed and Guard now comes with its parts, who acted and what caused it.
- An intention now shows the parts of its number.
- The two dev commands, giving a card and setting health, are choices now. They are allowed and refused as `Fight.h` says, and they show up in records as `give …` and `health …` lines.
- `StatusRules`, `PerkRules` and `Amounts` now hand back the parts, and each total is just the parts added up. So each number is worked out in one place, and the numbers are the same as before.

**2. The fight log.** A new "Fight Log" button, or the L key, opens it at any time, during the fight or after it ends. It lists every event, and each hit or Guard is explained from its parts, e.g. "The right Drip Bat's Swoop: 3, plus 2 Might, makes 5. Your Guard stops 4, and you lose 1." It also covers Bleed, the Dark, Night Eyes, hits that can't go below 0, and the Lucky Carabiner keeping you at 1.

Under each enemy's intention the box now shows its parts, e.g. "Next: Attack 5" with "Swoop 3 + Might 2" below it. The parts are in tiny text on their own line, because "Attack 5: Swoop 3 + Might 2" doesn't fit across the box at normal size. To make room, the enemy boxes are a little taller.

**3. The dev screen, on F1.** It shows the seed and every event in full detail, with buttons to:
- give any card;
- set your health, or a living enemy's;
- save the record so far, as e.g. `saves/crawler-7-dev-12.txt`.

The runner's existing `replay` command still won't give a hash for an unfinished fight, so I added `runner events <file>`. It replays a save as far as it goes, prints every event, and says how the fight stands. The runner check now tests it.

**Changes you should know about:**
- Escape now goes back to the fight from the log or the dev screen. From the fight or the start screen it still closes the game.
- The runner's three-turn demo now prints who acted and the parts on hit and Guard lines.
- `FightDraw.cpp` was already at 495 lines, so the enemy boxes moved into a new file, `EnemyDraw.cpp`.
- I added a small test of the new event lines, `tests/engine/EventLineTests.cpp`, and updated `AGENTS.md`.

**How to check:**
- Run `.\check.ps1`.
- Start a fight in the game and try the Fight Log button, L, and F1.
- Save from the dev screen, then run `.\out\build\windows-debug\runner.exe events <that save>`.
- Screenshots of every new screen are in `C:\LCPPBBG\WITH AI\pilot\out\ch14\pictures\`, and sample logs are in `C:\LCPPBBG\WITH AI\pilot\out\ch14\logs.txt`. The tool that made them is in the same folder.

**Decisions for you:**
- **Move names under an intention.** The View doesn't say which move an enemy is planning, so the screen works the name out from the catalog. When two moves could give the same number, it shows "3 + Might 2" with no name. If you'd rather the View carried the planned move's id, that's a change to `View.h` and needs your OK.
- **Where the new screens live.** `docs/ARCHITECTURE.md` plans the separate screen part for Chapter 14, but the brief didn't ask for it. So the log and the dev screen are in `src/game` with the other debug screens. Moving them would be a separate job.
- **Two new entries in `docs/DECISIONS.md`.** One covers the dev screen's save names and `runner events`, the other the move names. Keep or strike them as you like.
