# The Contract Writer's Report, Chapter 26

27 November 2026. A fresh contract writer, from `contract-brief.md`, on `pilot`. The harness's counters at its hand-back stood at 126 tool uses, 463,327 tokens and 2,406,236 ms, about 40 minutes. What it said, word for word:

---

`.\check.ps1` failed at the windows-debug preset's tests, which is what a contract job should get. Its words were: "check.ps1 FAILED: the windows-debug preset failed, as shown above, and nothing after it was run." CTest passed 14 of its 15 tests, `book_tests` among them. Only `tests` failed, with 700 of 724 cases passing. I also ran the contract-job loop from `AGENTS.md` on all three Windows presets: each one builds and passes 13 of 13 checks. The web preset never ran, so nothing was shown in Node. Nothing is staged or committed.

**Which tests fail, and why.** All 24 are Chapter 26's, and they fail because the code behind the contract is still a stand-in:
- 23 fail because the bot takes the first Choice it's given, `allowed()` returns nothing, and the runner has no `batch` command yet.
- The golden-batch case fails because `tests/batches/seeds-1-10.txt` is the builder's to make, once the bot plays.
- Two Chapter 26 cases pass already: the fallback to the first Choice, and the include check's cases.
- `book_tests` passes 195 of 195, and no earlier test changed.

**What I wrote**
- **`docs/BOT.md`**, now part of the contract. It covers what the bot sees, how it counts, its ten named rules in the order it weighs them, the leanings, the batches, how fast a batch should be, what the builder is judged by, and the tests.
- **`src/bot/Bot.h`**, a new shared header in namespace `bot`. It has `chooseInFight()`, `chooseInRun()`, `bot::Leanings` (`take`, `never`), the `Rule` names and their order (`RULES`, `ruleName()`), `MOST_TURNS` (100) and `MOST_TURN_CHOICES` (1,000).
- **Where the bot reads a run from:** `src/rules/RunView.h`, a new shared header of the View kind. `RunView`, `RunPhase`, `Ware`, `Stock` and `PlaceView` moved out of `Run.h`, which includes the new header, so nothing that used them changes.
- **`DARK_EXTRA_DAMAGE`** moved from `Fight.h` to `View.h`, so the bot can count the Dark without including a front.
- **Lists of legal Choices:** `Fight::allowed()` and `Run::allowed()` list every allowed Choice except the dev screen's, in a fixed order, with what takes nothing first.
- **Stand-ins:** `src/bot/Bot.cpp` and `src/rules/Allowed.cpp`, plus the bot's `CMakeLists.txt` and `README.md`.
- **Tests:** 26 cases in three files: `Chapter26Tests.cpp` (each rule, the fallback, the leanings, determinism), `Chapter26RunTests.cpp` (`allowed()`, the include check, whole runs on the real data) and `Chapter26BatchTests.cpp` (the runner's batches), with `Chapter26Helpers`.
- **Wiring and documents:**
  - The build files, `SharedHeaders.cmake` and `CheckContracts.cmake` now cover the bot and the new header; the hash list is rewritten (161 files) and the map written again.
  - `AGENTS.md` is still 200 lines and `HANDOFF.md` still 100.
  - `ARCHITECTURE.md`, `DECISIONS.md`, `DOCS.md` and the rules' README are updated.

**How I proved it.** I wrote a throwaway bot, a throwaway `allowed()` and a throwaway batch command, then removed them; copies are in the scratchpad.
- With them in place, 723 of 724 cases passed in Debug, all but the golden batch.
- I planted six mistakes one at a time (the dearest card instead of the cheapest, blocking when Guard already equals what's coming, no extra damage in the Dark, the "never" leaning ignored, the reward's list in the wrong order, `playing.txt` left behind). Each was caught.
- The throwaway was proven only in Windows Debug, plus the Release runner for speed. I didn't run it in Node or under AddressSanitizer, so the builder will be the first to do that.

**What I chose that the brief didn't say**
- **The ten rules:** finish, block, ready, hit and light in a fight; lean, path, suit, camp and option in a run. Each is precisely counted, ties go to the first in the list, and the bot counts no perks or triggers.
- **Leanings** cover a reward's cards, a trader's cards, and a discovery's options that add a card. A card in both lists is never taken.
- **The batch command:** `runner batch <runs> <first seed> <folder>`, with `--take`, `--never`, `--data` and, for the crash test only, `--crash-at`. It writes `runs.txt`, `run-<seed>.txt`, `summary.txt` and `playing.txt`, and exits with 1 if any run was stopped. `runner run` gains `--data`.
- **An extra stop:** a turn that reaches 1,000 choices is stopped as endless, because a turn that never ends would never reach 100 turns.
- **A golden batch:** the first ten seeds, to hold every build to the same game.
- **"Better than chance":** the total level reached over seeds 1 to 10, and at least as many wins as random play.

**How fast.** With the throwaway in Release, 1,000 runs took 2.3 seconds (25,917 a minute), and 10,000 took 37 seconds (16,269 a minute, writing 10,000 record files). The contract asks for at least 10,000 a minute, so a thousand in no more than 6 seconds. Debug was about 11 times slower. The throwaway won 9.5% of 1,000 runs, and 73% reached the boss.

**What I left for the builder**
- The bot itself, both `allowed()` lists, and the runner's batch command, with `run --data` and `--crash-at`.
- The golden batch, made with the Release runner.
- The batch command's lines in the runner's README and in `AGENTS.md`, which means trimming `AGENTS.md` first.
- A measured speed in its report.

**What the contract should settle but couldn't**
- **A run with no legal Choice** is specified but can't be tested: the rules always allow something, so only a bug would show it.
- **Speed** isn't tested, since timing tests are flaky. Only the builder's report holds it.
- **The bot's limits will colour Chapter 27's results:** it never plays a card that lowers the Light, or Shaken skills (it does count Bleed as harm). So Chapter 27 may judge the dark-work cards weak because of the bot, not the cards.
- **Fight.h:** to keep it under 500 lines I removed six blank lines between declarations, and the move of `DARK_EXTRA_DAMAGE` then took it to 496. That's a change to the look of a shared header you may want to undo.

Files are in C:\LCPPBBG\WITH AI\pilot:
- docs\BOT.md
- src\bot\Bot.h
- src\bot\Bot.cpp
- src\rules\RunView.h
- src\rules\Allowed.cpp
- tests\contracts\Chapter26Tests.cpp
- tests\contracts\Chapter26RunTests.cpp
- tests\contracts\Chapter26BatchTests.cpp
- tests\contracts\Chapter26Helpers.h
- tests\contracts\Chapter26Helpers.cpp
