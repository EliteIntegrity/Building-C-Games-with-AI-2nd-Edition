# The Contract Writer's Report, Chapter 27

27 November 2026. A fresh contract writer, from `contract-brief.md`, on `pilot`. The harness's counters: 166 tool uses, about 98 minutes and 388,416 tokens. What it said, word for word:

---

`.\check.ps1` failed, as it must for a contract job. It stopped at the `windows-debug` preset's `tests` program, with the other 14 of that preset's 15 CTest entries passing, and ran nothing after it. So I also ran the loop from `AGENTS.md`, plus the web preset by hand:

- **Windows:** all three presets build, and every check but the two test programs passes in each.
- **Web:** it builds, and all 18 of its checks pass.
- **Test programs:** `tests.exe` fails exactly 7 of its 743 cases, in Debug and in Node alike. All 7 are the new Chapter 27 cases, failing because the runner has no `numbers` or `compare` command and no `--stall`, the loader refuses `startingFinds`, and `newRun()` starts the hero with no finds. `book_tests` passes in both, its marked failures as expected.

Nothing is staged or committed, and the throwaway code is out of the tree (a copy is in the scratchpad as `throwaway.diff` and `Numbers.cpp.throwaway`). The job took about 2 hours 40 minutes against your 2, mostly long batches and builds running side by side.

## What I wrote
- **`docs/BALANCE.md`**, the rules:
  - **Fixed seeds:** a base batch of the first 10,000 seeds for the targets, and the first 2,000 for judging a card or a find.
  - **`runner numbers <folder> [--data <folder>]`:** writes `numbers.txt` by replaying each record. It covers where runs end, fights by kind and zone (turns, net health, Light at the end), places, silver, and each card's and find's offers, picks, plays and runs. It also prints a yes or no for each target, and refuses a batch whose records don't replay.
  - **`runner compare <first> <second>`:** a paired test in whole numbers. A difference means something when (b − a)² ≥ 4(a + b), and it gives no verdict under 1,000 seeds.
  - **The other sections:** John's seeds, trying a change in a trial folder, the bot-before-the-game rules, stalling, the placeholders, after a change (with the browser's run re-recorded by `tests/CheckBrowser.mjs` run by hand), and measured numbers.
- **Tests:** `tests/contracts/Chapter27Tests.cpp` and `Chapter27JudgeTests.cpp`, with `Chapter27Helpers.h/.cpp` and `Chapter27Count.cpp`, which counts each batch again independently.
- **Contract files changed** (each needs your OK):
  - `src/rules/Tuning.h`: a new `startingFinds` field.
  - The `newRun()` comment in `src/rules/Run.h`.
  - `docs/DATA.md`: the field, its two problems, and the fingerprint rule.
  - `docs/BOT.md`: `--stall` and the `stall` line in the summary.
  - `docs/DOCS.md`, and `tests/CheckContracts.cmake`, `tests/contracts.sha256` and `docs/MAP.md` written again.
- **Other docs:** `AGENTS.md` (still exactly 200 lines, no trimming needed), `docs/ARCHITECTURE.md`, `docs/DECISIONS.md` and `docs/HANDOFF.md` (98 lines; it had wrongly said `runner show` wasn't committed).

**The proof:** with throwaway code, all 7 cases passed. Of 9 planted mistakes, my tests caught 7. Hashing an empty `startingFinds` into the fingerprint is caught by the existing runner check (run-22's data line), not by mine. Counting a passed card once per target instead of once per card isn't caught, because the bot rarely ends a turn holding an attack it could aim two ways. I proved the new cases on Windows only, not in Node with the throwaway.

## Choices the brief didn't make
- **Finds are judged on a copy of the data** whose `tuning.json` gives `startingFinds`, rather than a batch option, so the records still replay. Empty or left out, it leaves the fingerprint as it was.
- **Stalling is played with `--stall`.** The runner hands the bot the legal choices minus Attack plays while the hero is hurt, up to turn 30, so the bot itself is unchanged.
- **"Nearly every winning deck" means at least 9 in 10** won decks, starter cards excluded.
- **"Mostly in the last third" means more than half** of the lost runs end on levels 9 to 13.
- **A batch with a stuck or endless run meets no target and judges nothing.**
- **John's runs only:** his practice fights aren't runs, so only seed 683113654 is in the table.
- **The bot's blind spots:** a card passed at least as often as it's played in its take batch judges the bot, not the card. Such a proposal waits for a fresh instance playing through `runner show`, or for you.

## Left for the builder
`runner numbers`, `runner compare`, `--stall`, loading `startingFinds` (with its problem words and fingerprint rule), `newRun()` using it, and the runner's README.

## What I measured, and what I couldn't settle
- **Base batch:** the bot won 886 of 10,000, so it misses the 1-in-5 target. 88% of losses are on levels 9 to 13, 6,538 of them at the boss, so it meets the losses target, and it meets the decks target.
- **The bot never takes 30 of the 70 cards that can be offered,** every Gear card and the lamp work among them. The base numbers say nothing about those; only their take batches will.
- **Heavy Hammer:** always taking it won 829 runs, against 964 never taking it, a verdict of worse. It's the first candidate for "better left untaken".
- **John's seed:** the bot won it on level 13, where he lost there.
- **The Seep Flask needs your decision.** Starting with it lifts wins from 886 to 2,277. Stalling with it drops them to 116, so stalling as `--stall` does it doesn't pay. But with the flask some fights never end, because the hero heals as fast as he's hurt: 2 endless runs without `--stall`, 8 with it. Under my rule, those stopped runs block any verdict on the flask until you decide.
- **The targets come from the brief,** since the rework plan isn't in the repo.
- **Batches ran at about 3,000 runs a minute** into the temp folder, against the 25,917 that `docs/BOT.md` measured. So judging every card would take about an hour and a half, which the builder should measure again in the build folder.

The measuring batches are in the scratchpad, `<scratchpad>\m`, if you want the numbers files.
