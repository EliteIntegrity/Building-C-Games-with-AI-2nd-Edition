# The Builder's Report, Chapter 27, Round 1

27 November 2026. A fresh builder, from `brief.md`, on `pilot`. The harness's counters: 225 tool uses, about 93 minutes and 407,698 tokens. Its proposals are `docs/balance/round-1.md` in the game. What it said, word for word:

---

`.\check.ps1` passed: every preset built, and every check passed in windows-debug (15 of 15), windows-release (15), windows-asan (15) and web (20), and the browser check passed in Edge. The first run had stopped at the docs check on two wording slips in the handover. I fixed them and ran the whole command again. Nothing is staged or committed, and no golden record, the golden batch or the contract hashes changed. The job took about 4 hours, not 3, mostly the check twice and another 16-thread job (`tune4.exe`, not mine) sharing the machine.

## What I built
- **`runner numbers <folder> [--data <folder>]`** (`Numbers.cpp`, `Tally.h/.cpp`, `TallyLines.cpp`). It replays each record and writes `numbers.txt` as `docs/BALANCE.md` says. It removes any old `numbers.txt` before reading anything, so every refusal leaves none, and it says why a record doesn't replay.
- **`runner compare`** (`Compare.cpp`). Both commands read `runs.txt` through one reader, `RunsFile.h/.cpp`.
- **`--stall`**, in the runner (`BotRun.cpp`, `STALL_TURNS = 30`). The bot is unchanged.
- **`startingFinds`**: read by the loader, started with by `newRun()`, and added to the fingerprint only when there are some, so the golden records keep their hashes.
- **Tests:** all 7 contract cases pass on Windows and in Node. My own cases are in `tests/engine/BalanceTests.cpp`; the runner built before this work fails them.
- **Documents:** the runner's README, `docs/DECISIONS.md`, `docs/HANDOFF.md` (99 lines), `AGENTS.md` (200 lines) and the map, written again.

## Round 1 against the targets
These match the contract writer's numbers exactly.

| Target | Measured | Met |
|---|---|---|
| Wins 1 in 5 to 1 in 3 | 886 of 10,000 (8.9%) | no |
| Losses mostly on levels 9–13 | 8,067 of 9,114 (88.5%), 6,538 at the boss | yes |
| No card in 9 of 10 winning decks | none | yes |
| No card better left untaken | 25 cards `worse` when always taken | no |

- **Cards (70):** 14 `better`, 31 `same`, 25 `worse`. Seven of the `worse` judge the bot, not the card: the darkening cards, which it never plays. The bot's own picks never take 31 cards, one more than the contract writer counted, all 13 Gear among them.
- **Finds (25):** 19 `better`, 5 `same`, 1 `worse` (Oil Can).
- **Stalling** doesn't pay. With the Seep Flask, the judging seeds won 464 without `--stall` and 19 with it. Over 10,000 seeds it was 2,277 against 116.
- **Endless fights aren't the flask's alone.** Always taking Sure Footing or Hold Fast leaves 2 endless runs each, with no flask: enough Guard on both sides and the fight never ends.
- **John's seed:** the bot won on level 13, where he lost.
- **Speed:** alone, a batch plays 12,940 runs a minute and `numbers` counts 5,339 a minute. All 170 Round 1 batches, 344,001 runs, played and counted 18 at once in 12½ minutes.

## Proposals (`docs/balance/round-1.md`)
All tried on copies in `%TEMP%\wickdown-trial`, about 2 GB, which can be thrown away. The bot and rule trials used a runner built from a copy of the code, with switches that are off by default. With them off, it played byte for byte the same runs as the game's runner.

1. **The bot takes Gear** (bot). Taking every Gear card offered won 383 of 2,000 against 192, `better`, 19.2%. That's at the edge of the target without changing any game number.
2. **The cold** (new rule). From turn 30 of a fight, the hero loses 1, 2, 3… health at the start of each turn, which Guard doesn't stop. It ends every endless fight (0 left in any batch), costs about 1 run in 2,000, and 4 of 10,000 with the flask. Starting at turn 20, or a Dark that deepens, cost noticeably more.
3. **Heavy Hammer 11 → 14 damage** (data). At 13 it's still `worse` when always taken; at 14 it's `same` (46 seeds to 41).

**Weighed, not proposed: the book's order of Choices.** Changing the order in a fight did nothing. Between fights it won more over 10,000 seeds (1,041 against 886), but those batches had endless runs, so they judge nothing as they are. Once the bot takes Gear, the order adds nothing (384 against 383).

## For you to decide
- Yes or no on proposals 1–3. Proposal 1 changes the contract file `docs/BOT.md`, and proposal 2 is a rules change, so `RULES_VERSION` goes up and the golden records are made again.
- Whether to re-judge the 11 card and 2 find verdicts that were near the line on 10,000 seeds now, or in Round 2 after the bot change. I left them for time.
- The darkening cards, Oil Can and the perk-only finds wait for a second player, by `runner show` or by you.
