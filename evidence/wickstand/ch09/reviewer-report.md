# The Reviewer's Report, Wickstand's Chapter 9

20 November 2026. A fresh Claude instance, given `review-brief.md` word for word, reviewed Wickstand's Part 2 work, the four commits from `b1ef91f` to `caecd26`. Codex was out of tokens, so a fresh Claude made the review, as decision 15 of `REWORK PLAN.md` records. Its report is in the repository as `docs/reviews/part2.md`, and a copy is beside this file. The harness's counters: 64 tool uses, about 27 minutes and 255,832 tokens. Its closing message, word for word:

---

I wrote the report to `C:\LCPPBBG\WITH AI\wickstand\docs\reviews\part2.md`. Nothing else in the repository changed: `git status` shows only the new `docs/reviews/` folder, and nothing was committed.

**Findings by mark:** no must fix, 3 should fix and 14 could fix. There's one more could fix from before these commits, listed on its own.

The three should fix:
1. **Saved records can overwrite each other.** Two records saved at the same step get the same name, so the second silently replaces the first. That breaks decision 17's promise that two saves from one run never clash. A probe showed it.
2. **`check.cmd` can pass after a crash.** `if errorlevel 1` misses negative exit codes, such as a crash's 0xC0000005, so the one command can still end with "every check passed". A probe showed it.
3. **The contract check misses unlisted files.** It only checks what `tests/contract.txt` lists, so a new rules test file or golden record that nobody adds to the list is never protected.

Among the could fix items, two need John to decide, because the files involved are in the contract:
- **A won run at 0 health:** skipping to 10:00 and setting the health to 0 makes the next step a win with the caver at 0 health. That contradicts `run.h`'s "At 0, the caver falls in the next step". A probe showed it.
- **`record.h` changed:** its public part changed, though the brief's OK named only `run.h`. The change was needed for "so a record keeps it", so it probably only needs his word.

I found nothing that makes a record replay differently on another build. On my clone at `caecd26`, `check.cmd` passed all three presets, 17 of 17 checks each. Two helpers I started reviewed the build checks and the flow, app and look code, and I folded their findings into the report. The ones marked "proved" were shown by probes in my own temp folder.

**Couldn't check:**
- The browser build, which doesn't exist yet.
- How the dev screen, bats and rings look on screen, since no window was shown.
- Whether `check.cmd` can pass after Ctrl+C, which needs someone at the keyboard.
- Whether the dev screen's tests were written before its code, as its brief asked, since the job is a single commit.
- Whether the AI tools in use create `.claude` or `.vscode` folders inside the game's folder, which would make the size check fail.

## A Note on the Counters

Added 20 November 2026 by the lead. The reviewer started two helpers of its own, for the build checks and for the flow, app and look code. From the session's records, they took 74 tool uses and about 538,000 tokens between them, beside the reviewer's own counters above.
