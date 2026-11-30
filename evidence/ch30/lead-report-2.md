# The Lead's Second Report, Chapter 30

16 November 2026, 21:57. The same lead instance, resumed with `part6-review/to-the-lead.md`, on the review of Part 6's four findings on its branch. The harness's counters at this hand-back stood at 69 tool calls, 560,869 tokens and 3,113,908 ms, about 52 minutes. Word for word:

---

All four findings are dealt with: three fixed, and one kept as it was, with my contract now saying so. The one command passes on `supplies` at `1818a5a`, with the fixes merged: `PASSED: every preset built, and every check passed: windows-debug, windows-release, windows-asan, web`, exit code 0. That's 740 test cases, the same in Node.

## What I decided, and why
1. **Different hash at a reward that offers a supply: real, fixed.** This was my own mistake. My brief asked for the offer to be written into the run's text, and my contract test compared only the run's last hash. The design says a run that takes no supply plays out "to the same hash", and that has to mean after every choice. So the run's text now leaves out the supply on offer; it follows from the seed, the place, the catalog and the tuning anyway.
   - My contract commit `00f275a` says so in `Run.h`, and its test now compares the hash at every reward.
   - The builder added a check that replays the golden run with the data's supplies and without them, comparing the hash after every choice.
   - My reviewer cut the golden run at all 164 points and replayed each with `main`'s runner and ours. All agree, including 6550581598409462533 at the first reward.
   - Your note about the fingerprint went into the handover: a data folder without `supplies.json` still has a fingerprint other than `main`'s.
2. **No test of using a supply from a stale tag: real, fixed.** Writing the test showed that a stale tag could never appear, because the tags were drawn from the fight's View. The builder now draws them from the table's own view, as the rest of the caver's side is drawn. The new test fails if Use goes by the place shown instead of the id.
3. **The run's View holds the pack the fight began with: real, kept as it is.** The run's health and finds behave the same way during a fight, and one rule for all three is easier to keep than a pack that alone follows the fight. `View.h`, in my contract commit, now says this plainly.
4. **The reward's supply panel would cover a fourth card: real, fixed.** The tuning allows one to five cards. The cards and the panel are now laid out as one centred row, with a test at five cards.

My reviewer's read of those fixes found one more thing. Fix 2 had opened a way for the words shown on a stale tag to turn into the next supply's, so Use would use a supply the player never chose. It's now fixed: the words keep their supply by its id and go away once that supply is gone.

## How the builder and reviewer did
- **Builder:** two rounds, both with the one command passed and each test seen failing first. It found that the stale-tag test I asked for couldn't happen as the table was drawn, and said so plainly in its report.
- **Reviewer:** one short round. It compared every cut of the golden run against `main`'s runner, which is stronger than any test we have, and caught the new words bug before it reached you.
- I gave both agents my address for questions this time. Neither needed it.

## What I'd do differently
- Write the contract test to the design's promise as it's worded. "To the same hash" meant every hash, and I tested only the last one.
- Before asking for a test of a situation, check the situation can actually happen. Making it possible here opened the words bug.

## Commits since your message
- `00f275a` contract, `eaac6f8` contracts list
- `5dc94db` builder's fixes, `0877207` merge, `5fb65cc` handover
- `3956e68` builder's stale-tag fix, `e562c42` merge, `1818a5a` handover

`main` has only your commits since then; I changed nothing there and pushed nothing.

## Time and tokens since your message
- **Me:** 21:05 to 21:57, about 52 minutes. My own token count isn't reported to me.
- **Builder:** two rounds, about 30 minutes of work and 41 tool calls. Its token figure rose from 461,540 to 522,249; that figure looks like a running total of its context, not tokens processed.
- **Reviewer:** one round, about 4 minutes and 21 tool calls. Its figure rose from 314,241 to 350,416.

Everything from this round is in `C:\LCPPBBG\WITH AI\evidence\ch30\lead`: your message, my verdicts, both follow-ups to the builder and one to the reviewer, and their reports, all word for word:
- `part6-from-the-owner.md`
- `part6-verdicts.md`
- `review-verdicts-3.md`
- `builder-followup-4.md`, `builder-report-4.md`
- `builder-followup-5.md`, `builder-report-5.md`
- `review-followup-2.md`, `review-report-3.md`
