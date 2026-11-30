# The Run End and Shadow Builder's Follow-up, Chapter 29

29 November 2026. The same builder, after the lead undid the shadow change: the screen draws a creature's eyes in a shadow, so the bot seeing it was already what a player sees. The lead looked at the run's end pictures and committed the work. The harness's counters for the follow-up: 38 tool uses and about 21 minutes; its token count, 523,905, is the whole session's. What it said, word for word:

---

I've undone the shadow change as you decided and kept the run's end. The batch is back to exactly 859 of 2,000, and `check.cmd` ends "all 4 presets built, and every check passed with each". Nothing is committed.

**What I undid**
- **Eyes in a shadow:** `drawEyes` and `glimpseOf` are back as they were in `light.cpp` and `shown.cpp`. The screen draws a creature's eyes in a shadow again, and the bot sees it as before.
- **The shadow's sides:** these came out too. Along the lines from the lamp, a shadow's start moved by up to 21 pixels when the caver stood against a big stalagmite (about 9 pixels for a mid-sized one), which is far more than a fraction of a pixel. With nothing in the bot using shadows any more, the shadows are drawn by the original code.
- **Its tests and documents:** the shadow test and its additions to the flicker test are gone, so there are now 419 test cases. The bot's README is back as it was, and so is the clause on the design's shadow line.
- **What I kept in `shown.h`:** only `kHelmetRolled`, the helmet's 9-pixel roll, which the run's end's layout test uses.

**The run's end** is kept whole: the results' timing and Enter skipping ahead, the drift, the upgrades taken, the layout in `look/fit.h` and its tests.

**The win aim's batch** (seeds 1 to 2,000, random cards):

| | Decision 35 | Now |
|---|---|---|
| Won | 859, 43.0% | **859, 43.0%** |
| Seeds 1–1,000 and 1,001–2,000 | 441 and 418 | 441 and 418 |
| Average fall time | 7:02 | 7:02 |

Every run won or fell; none was still going or crashed. That's expected, since nothing the bot sees or does differs from decision 35's bot.

**The frozen bot run**, played again last, is byte for byte the one already committed: seed 64 falls at 2:32 and replays to `65fd751de7a0e03a`. So `tests/batch/frozen`, its planted faults and `tests/batch.cmake` are all unchanged.

**Decision 36** now gives the brief's claim and what I found. The screen draws the eyes in a shadow, as the design's "in the dark too" says, so the bot already saw what a player sees. The only difference is a 0.14-second blink, through which the bot remembers the creature anyway. It also records the hiding I first did (790 of 2,000) and your undoing of it. The handover is back in line too, and I made `docs/MAP.md` again.

I retook the "after" pictures with the final code. The pairs are in `%TEMP%\wickstand-ch29-results\pairs`, with the single pictures in `shots\before` and `shots\after` beside them. This batch is in `batch2` in the same folder.
