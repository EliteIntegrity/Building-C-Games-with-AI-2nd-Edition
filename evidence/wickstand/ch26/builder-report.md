# The Builder's Report, Wickstand's Chapter 26

27 November 2026. A fresh builder, from `brief.md`, on `main`. The harness's counters at its hand-back stood at 165 tool uses, 415,225 tokens and 2,397,799 ms, about 40 minutes. The batches' summaries are in `batches`. What it said, word for word:

---

`check.cmd` ended with "check: all 4 presets built, and every check passed with each". That covers `windows-debug`, `windows-release`, `windows-asan` and `web`. No golden fingerprint changed, nothing in `tests/records` was touched, and nothing is staged or committed.

## What I built
- **The bot, in `tools/bot`.** It's a static library, `bot`, shared by the tests and the tools. It plays through the flow one step per frame, pressing what a player would press and holding the walking keys (each -100, 0 or 100 across and down).
- **What it reads** is a `Sight` (`sight.h`), which `see.cpp` builds each frame:
  - the screen that's up, where the caver is, and its health as the HUD counts it;
  - how far the light reaches;
  - creatures on the view that are lit or within eye range (1.7 × reach + 36), plus a bat in its tell anywhere on the view;
  - a bat's state: hanging still (with its ring), swooping (with its streak's direction) or fluttering;
  - the sparks;
  - while the cards are up, the three cards and the levels taken.
  - Nothing else from the rules reaches it. `tools/bot/README.md` lists all of this.
- **The check that holds it there.** `tests/borders.cmake` now takes the bot's folder (`-D BOT=tools/bot`). It fails when:
  - `sight.h` includes anything beyond base and the standard library;
  - `bot.h`/`bot.cpp` include anything beyond `bot/sight.h`, `flow/commands.h` and base, or include `base/rng.h`;
  - any bot file breaks the rules' habits (no clocks, no `<random>`, no inexact math).
  - It has 13 planted faults in `tests/borders/bot` and a new `borders-fails-on-no-bot`. A test also changes everything hidden in a world and confirms the sight and the orders don't change.
- **The batch tool, `tools/batch.cpp` (`batch.exe`).** Options are `--runs`, `--first`, `--out`, `--take <upgrade>` / `--shun <upgrade>`, and `--player still|chance` for the two comparison players.
  - It writes `summary.txt` (a line per run plus totals) and `records/seed-N.txt` for each run.
  - A run still going a minute past its time, or a crash, is named by its seed and the batch goes on. On Windows that includes hard faults.
  - **In Node it can't catch a crash:** a C++ throw or a trap ends the tool, and the console's last line names the seed. The crash test is skipped there, using a new `WICKSTAND_CATCHES_THROWS` setting.
  - CTest's new `batch` test runs the tool on two short runs on every preset except ASan.
- **Tests:** 26 new test cases in `tests/bot_sight_tests.cpp`, `bot_tests.cpp` and `bot_play_tests.cpp`. I wrote them alongside the code rather than strictly before each change. Afterwards I turned each rule off one at a time and saw its own test fail every time.
- **`CMakeLists.txt` went past 500 lines,** so I moved its CTest section unchanged into `tests/checks.cmake`, which it includes.
- **Docs:** decision 31 added, the map remade, and `AGENTS.md`, `ARCHITECTURE.md` and `HANDOFF.md` brought up to date.

## The bot's rules
Each rule is a function in `bot.cpp` with its numbers beside it.

**Walking:**
1. **dodge:** walk across a hanging bat's line, or off a swooping bat's line.
2. **keepClear:** walk away from crawlers within 110 px.
3. **hunt:** when above half health and not crowded, walk at a fluttering bat or at the nearest crawler not yet in reach.
4. **gather:** when no crawler is close, walk to the nearest spark within 260 px.
5. **homeward:** beyond 500 px from the middle, walk back toward it.

**Cards:**
1. **lean:** take the named upgrade whenever it's offered, or never take it.
2. **mend:** at half health or less, take Field Dressing, otherwise Stout Heart.
3. **fewest:** take the upgrade with the fewest levels, the leftmost of any that tie.

## A first batch of 100 (seeds 1–100, Release)

| Player | Won | Fell | Average time | Hurt by (pale / elder / bats) |
|---|---|---|---|---|
| Bot | 85 | 15 (at 8:12 on average) | 9:43 | 90% / 9% / 0% |
| Standing still | 0 | 100 | 1:52 | 59% / 1% / 40% |
| Walking by chance | 0 | 100 | 2:02 | 92% / 0% / 8% |

- The bot averaged level 9.8 and took 115 damage a run. No run was still going and none crashed.
- **Speed:** about 16 ten-minute runs a minute in `windows-release` (51.6 µs a frame), so a thousand runs take about an hour. Node manages about 12.5 a minute.
- **Windows and Node agree:** a 10-run batch gave byte-identical summaries and records on both.
- A record is about 16,500 lines; 100 runs came to 22 MB.

## For you to decide
1. **The bot dodges every swoop,** so bats deal about 0% of its damage, against the design's aim of a quarter to a third. You could keep the aim and make the bot react later, or change the aim.
2. **The bot is much stronger than the aim.** The design wants a sensible bot to win about half its runs; this one wins 85%. Tuning the game to this bot would make it much harder for people.
3. **It takes cards by plain rules, not "at random"** as the balance aims say. That's because the brief gave it no chance of its own. In effect the leftmost of a tie is a random card, but it isn't the same bot.
4. **It knows where it is in the chamber.** It sees positions from the chamber's middle and uses that only to stay away from the wall, which it doesn't see. It also ignores the lost cavers' lamps and the rock.
5. **Crashes in Node end the tool.** Building the web's tools with exception catching would change that; I left it as is.
6. **Speed:** a thousand runs take about an hour in one process. Running several batches at once, each with its own `--first` and `--out`, already uses more cores; threads in the tool would be the other route.
7. **Test times:** the bot's tests add about 1.4 s in Debug and 2.8 s in ASan. The whole Debug suite took about 17 s in this check, so the "about eight seconds" in `AGENTS.md` is stale. I didn't change that figure.

## How to check
- Run `cmd /c ".\check.cmd"`.
- Then `out\build\windows-release\batch.exe --runs 10 --out C:\Temp\b`, and replay any record from `C:\Temp\b\records` with `replay.exe`.

Main files:
- C:\LCPPBBG\WITH AI\wickstand\tools\bot\ (README.md, sight.h, see.h/.cpp, bot.h/.cpp, batch.h/.cpp)
- C:\LCPPBBG\WITH AI\wickstand\tools\batch.cpp
- C:\LCPPBBG\WITH AI\wickstand\tests\bot_sight_tests.cpp, bot_tests.cpp, bot_play_tests.cpp
- C:\LCPPBBG\WITH AI\wickstand\tests\borders.cmake, tests\borders\bot\, tests\checks.cmake
- C:\LCPPBBG\WITH AI\wickstand\docs\DECISIONS.md (decision 31)

The 100-run summaries are in <scratchpad>\ws26\ (bot100, still100 and chance100, each with a summary.txt).
