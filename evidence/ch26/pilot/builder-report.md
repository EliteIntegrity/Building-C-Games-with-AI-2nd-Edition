# The Builder's Report, Chapter 26

27 November 2026. A fresh builder, from `brief.md`, on `pilot`. The harness's counters: 144 tool uses, about 46 minutes and 386,143 tokens. The first batch's summaries are in `batches`. What it said, word for word:

---

`.\check.ps1` passed. Its last words were: "check.ps1 passed: every preset built, and every check passed in each: windows-debug, windows-release, windows-asan, web." It also said "the browser check passed, in Edge." It took 18.5 minutes and exited with 0. Every preset ran `tests` 728/728, `book_tests` 195/195 (4 skipped, as before) and `canvas_tests` 28/28, the same counts on Windows, under AddressSanitizer and in Node. No golden record's hash changed. Nothing is staged or committed, and no contract file was touched; the contract check passes.

**What I changed** (all in `C:\LCPPBBG\WITH AI\pilot`)
- **The lists of legal Choices:** `src/rules/Allowed.cpp` now gives the fight's and the run's real `allowed()`. Each tries every Choice in the order Fight.h and Run.h give and keeps the ones `canApply()` allows, so the list can't drift from the rules.
- **The bot:** the fight's five rules are in `src/bot/Bot.cpp`, the run's five in the new `src/bot/RunRules.cpp`, and what they count in the new `src/bot/Count.h` and `Count.cpp`. All of the contract's rule cases passed on the first build.
- **The runner:**
  - `runner batch` is in the new `src/runner/Batch.cpp`, with each run the bot plays in `BotRun.cpp`.
  - Data loading moved into `Data.cpp`, which every command now uses; that is what gives `runner run <save> --data <folder>`.
  - `--crash-at` is there for the contract's crash test.
  - `main.cpp` sends `batch` to the new code.
- **The golden batch:** `tests/batches/seeds-1-10.txt`, made with the Release runner. Debug's batch matches it byte for byte, and every preset's test passed against it.
- **Tests that fail without the changes:** the contract's 24 failing cases, plus four of mine.
  - `tests/engine/BotCountTests.cpp` pins a counting choice the contract left open (question 1 below).
  - `tests/engine/BatchTests.cpp` checks that bad data, an option given twice or with nothing after it, and a stale `summary.txt` left by a crashed batch are each handled before anything is played.
- **Documents:**
  - Updated: the READMEs for the bot, runner and rules; the map (written again); `docs/ARCHITECTURE.md` (bot size, the golden batch, folders); a new entry in `docs/DECISIONS.md`; and `docs/HANDOFF.md`.
  - `AGENTS.md` got the `docs/BOT.md` pointer and the command that makes the golden batch again.
  - I trimmed `AGENTS.md` back to 200 lines and `HANDOFF.md` to 100. Please check the trims:
    - **`AGENTS.md`:** the code-style naming rules merged into one bullet; the two SDL settings on one line; the include-check sentence folded into the paragraph before it; the date dropped from the check.ps1 timing; one paragraph rewrapped.
    - **`HANDOFF.md`:** the list of contract files replaced by a pointer to the list in `AGENTS.md`.

**The first batch: 1,000 runs from seed 1, Release build**

| | Bot | Random | Always first |
|---|---|---|---|
| Won | 95 (9.5%) | 0 | 0 |
| Lost | 905 | 1,000 | 1,000 |
| Stuck or endless | 0 | 0 | 0 |
| Mean level | 11.8 | 5.9 | 1.0 |
| Reached the boss | 729 | 12 | 0 |

- **Where the bot's other runs ended:**
  - 634 lost to the boss: Last Lamplighter 236, The Unlit 206, The Unlit and a Moth 192.
  - 233 lost in hard fights, mostly Deep Warden 91, Mother 49, Lamp Thief 41 and Pale Twins 40.
  - Only 38 lost in normal fights.
- **Random play** mostly died on levels 4, 5 and 7, in normal fights (679) and hard fights (309). The Moth Queen killed most (114).
- **Always the first Choice** only ever ends the turn, so every run died in its first fight, after 5 to 13 turns.
- **How long the bot's fights lasted:** 6,815 fights, 4.7 turns on average and 33 at most. Normal fights took 3.6, hard fights 9.2 and the boss 9.9. Of the 5,472 normal fights it won, 4,806 ended in the Bright.
- **Speed with `runner batch 1000 1 <folder>`:**
  - 1,000 runs took 1,563–1,722 ms over three tries, about 38,000 a minute.
  - 10,000 runs into one folder took 34.8 s, 17,253 a minute, and won 886.
  - Debug managed about 2,830 a minute.
  - This meets the contract: at least 10,000 a minute, and 1,000 runs in 6 seconds or less.
- **Where the numbers came from:** the per-fight figures come from a throwaway harness in `out/ch26/firstbatch` (not in git, noted in the handover). Its bot runs gave the same 95 wins as the runner's batch.

**Decisions for you**
1. **The strongest attack in the Dark.** I read it as each Attack move's damage plus `DARK_EXTRA_DAMAGE` on each of that move's own hits, then the highest of those. So 3×3 beats 10×1 in the Dark. The other reading picks the move with the most damage first and then adds the Dark's extra. Is mine right?
2. **Three additions the contract didn't ask for:**
   - A batch removes a `summary.txt` left by an earlier batch as it starts, so a crashed batch leaves none.
   - A run whose front refuses the bot's Choice is stopped as `stuck`. That can only happen through a bug.
   - `--data` or `--crash-at` named twice is refused.

   Keep them?
3. **The golden batch has no won run.** Seeds 1 to 10 all lose: two on level 9 and eight to the boss. Seed 17 wins, if you'd like the golden batch to cover a win, but that would mean changing the contract's choice of seeds.
4. **For Chapter 27's brief:** the contract report's "never plays a card that lowers the Light" isn't quite right.
   - The bot does play Rockfall, Blasting Charge and Lights Out for their damage, and Close the Shutter for its Guard, lowering the Light along the way.
   - What it never plays is a card for its draws, Stamina, Shaken or darkening alone: Burn the Oil, Snuff the Wick, Douse, Embrace the Dark, Magnesium Flash.
   - It counts no perk.

   The handover says so.

The first batch's outputs are in `<scratchpad>\`, in `batch1000`, `batch10000`, `firstbatch.txt` and `check.txt`.
