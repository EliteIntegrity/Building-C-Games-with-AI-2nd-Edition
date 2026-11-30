# The Run End and Shadow Builder's Report, Chapter 29

29 November 2026. A fresh builder, from `results-brief.md`, after the look check. It found the brief's premise about the shadow wrong: the screen draws a creature's eyes in a shadow, so the bot seeing it matched what a player sees. It changed the look to hide them instead, which made the wedges harsher and took the bot's wins to 790 of 2,000. The lead undid that part, keeping the run's end, in `results-report-followup-1.md`. The harness's counters at its hand-back stood at 229 tool uses, 488,101 tokens and 3,066,683 ms, about 51 minutes. What it said, word for word:

---

I've done both jobs, and `check.cmd` ends "all 4 presets built, and every check passed with each". The batch shows the bot now wins 790 of 2,000 runs, against decision 35's 859, which puts it just under the win aim's floor. No golden fingerprint changed, the version stays 0.5.0, no contract file changed, and nothing is committed. It took about an hour.

**The run's end** (the flow and the look only)
- **Timing:** the results now come 3.4 seconds after a fall and 4.5 after a win. Until then the scene plays with the HUD up. Enter after the first second skips ahead to them, and Enter on them goes again, so one press never does both.
- **The drift:** as the results come, the view drifts up over a second, after a fall or a win, so the caver lies 92 pixels below the middle.
- **The upgrades taken:** they're listed under "Runs won" with `drawTaken`, the code the cards use, in the cards' four columns. Fewer than four are centred, and none taken shows nothing.
- **Layout:** every line's place is now in `look/fit.h`. A new test checks that, with all five tally rows and all twelve upgrades, every line stays 47 pixels clear of the caver. That's the helmet's 9-pixel roll plus how far the eyes shine once the lamp is out.
- **Two choices that differ from the prototype:**
  - The words fade in after the drift, not during it. Doing both at once let the eyes slide under the upgrade list for about half a second.
  - The heading and tally sit 10 pixels higher than before, to make room for three rows of upgrades.

**What the bot sees in a shadow**
- **A correction to the brief:** the screen didn't actually hide a creature in a shadow. Its body was dark, but its eyes were still drawn: at 35% brightness well inside the light, and full brightness near its edge. The design's line "in the dark too" says the same.
- **What I did:** so that the creature is unseen to the bot and to a player through one projection, `flow/shown.h` now works out each stalagmite's shadow. The look cuts its shadows by it and no longer draws eyes in a shadow inside the light. The bot's `glimpseOf` sees nothing there.
  - Beyond the light, eyes still shine as before, and a bat's tell still shows wherever it hangs.
  - I added a clause to the design's shadow line to match.
- **The look changed slightly:** eyes now vanish inside a lit wedge, which makes the wedges a little harsher. Undoing it is one condition in `drawEyes` and one in `glimpseOf`.
- **The shadow's sides:** they now run along the lines from the lamp past the stalagmite's sides. The drawn wedge moves by a fraction of a pixel except right beside a stalagmite. This makes a wider light's shadow always contain a narrower one's, so the bot can be held to the shadows at the brightest flicker.
- **Tests:** a new test fails without the change. The every-flicker, every-jolt test now covers the shadows' edges too. Node plays the same runs as Windows.

**The win aim's batch** (seeds 1 to 2,000, random cards, ten parts of 200)

| | Decision 35 | Now |
|---|---|---|
| Won | 859, 43.0% | **790, 39.5%** (95% range 37.4% to 41.6%) |
| Seeds 1–1,000 and 1,001–2,000 | 441 and 418 | 402 and 388 |
| Average fall time | 7:02 | 6:54 |

Every run won or fell; none was still going or crashed. 39.5% is just under the 4-in-10 floor. I changed no numbers. Your options are to read the aim as met, tune for it, or soften the wedges.

**The frozen bot run** was frozen again last. Seed 64 now falls at 9:57 instead of 2:32, so its check takes about 41 seconds in Debug. I re-planted its test faults to match the new run. The bot's own-rules batch (1,171 of 2,000) wasn't played again.

**Pictures** are in `%TEMP%\wickstand-ch29-results`, taken with the look check's picture program from a clone in that folder:
- `shots\before` and `shots\after` hold seed 7's fall, John's win and a bot fall (seed 4), each at the same moments.
- `pairs\1_fall_seven.png`, `pairs\2_fall_bot.png` and `pairs\3_win_john.png` set before and after side by side.

The batch's parts and the frozen tool are in `batch` in the same folder. Before and after reach the same fingerprints at every moment, so the run itself is unchanged.

**Documents:** I added decision 36 to `docs/DECISIONS.md`, and updated `docs/HANDOFF.md`, `docs/DESIGN.md`, `docs/ARCHITECTURE.md`, the flow's, look's and bot's READMEs, and `docs/MAP.md`.
