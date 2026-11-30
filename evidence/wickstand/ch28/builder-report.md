# The Builder's Report, Wickstand's Evening, Chapter 28

28 November 2026. A fresh builder, from `brief.md`, on `main`, while three builders worked on the sister game. The harness's counters at its hand-back stood at 246 tool uses, 470,765 tokens and 8,965,240 ms, about 149 minutes. Its trial programs, tables and pictures were in the temp folder; its pictures are in `shots`. What it said, word for word:

---

`check.cmd` ended with **"check: all 4 presets built, and every check passed with each"** (exit 0), run after the last code change. After it I only corrected one number in the wording of `DECISIONS.md` and `HANDOFF.md`, and no check reads those. Nothing is staged or committed. No rule or tuning changed, so the version stays 0.5.0 and the golden runs are untouched.

## What I built
- **The bot uses its reach.** A new `pickArc` in `src/flow/arc.h` works out the pick's arc as the screen shows it. The bot's sight now holds `reach` from it, and the look draws the arc with the same function. The hunt rule counts a crawler as in reach once its edge is 10 px inside the reach. At the starting reach of 32 that's the old fixed 22, so until Long Haft is taken the bot plays exactly as before. The new hunt test failed before the rule changed.
- **The arc:** faint, at the pick's reach, as wide as the swing, with a twin behind for Backswing. It turns smoothly and never jumps.
- **The bats' tell:** red eyes, and a 2 px white ring that closes from 48 px to 12 and blinks four times.
- **Each Pale Crawler** has a slight tint of its own.
- The tell, the arc's stretches and the tints are worked out in `src/look/signs.h`, with tests. There are 11 new test cases (393 in all).
- **Decision 32** now says the quarter-second reaction was the lead's call. **Decision 34** records this job. The design, architecture, handover, READMEs and map are updated.

## The numbers
- **John's three runs:**
  - The bats dealt **26.5%** of his damage: 72%, 40% and 11% run by run. That is inside the design's aim of a quarter to a third.
  - He took **20.9 damage a minute** (7.0, 18.5 and 38.0). He won twice and fell once, **at 9:33**.
  - 5.5% of swoops hit him, against 0.2% for the bot.
- **Reaction times:**
  - John's keys show no reaction to a tell: they change no sooner after one than at any other moment. He was nearly always walking already, which clears most swoops.
  - The bot's keys show its quarter second plainly.
  - A trial with the bot reacting 0.35, 0.45 and 0.55 s late was still hit by at most 1.0% of swoops, and its wins moved by no more than chance.
  - **My recommendation is to keep 0.25 s.** What a lag can't copy is John not noticing a tell, which would need a new rule, not a new number.
- **A bigger gap:** John fells about 190 creatures a minute and reaches level 24. The bot fells about 50 and reaches level 10, keeping ahead of a swarm that grows behind it.
- **Win aim with random cards:** 816 of 2,000 seeds (40.8%, 95% range 38.6–43.0%). That is still at the floor of the aim.
- **Every upgrade, always taken, now wins 3 to 8 in 10:**
  - Long Haft rose from **289 to 319**. Wide Swing (301) and Hot Wick (320) are now closest to the floor.
  - Taken against never taken: 3 better, 3 the same, 6 worse.
  - Heavy Pick moved from worse to the same. Long Haft is still worse (z −7.3, was −8.8).

**How the batches were played:** only the 12,222 runs that had taken Long Haft were replayed, because the bot plays every other run exactly as before. 160 untouched seeds replayed byte for byte the same, which checks that. Seeds 1,001 to 2,000 of the random-card batch were played fresh. I stopped the job before the base batch with the bot's own card rules, since the brief didn't ask for it. Everything ran at Idle priority, never more than 8 tools at once.

## Decisions for you
1. Do you agree to keep the 0.25 s reaction?
2. The bot's fighting, not its reaction time, is what makes it unlike John, and it judges upgrades taking about 9 a run where he took 21 to 26. Should its walking rules come before the next balance change?
3. The arc points at the creature the pick will swing at, not strictly where the caver faces, because that is how the pick aims. John asked for "[...]" and judges it in his next playtest.
4. The win aim sits right at its floor of 4 in 10, which more seeds won't settle. Should it be read as met, or lifted?
5. Measuring John's runs is a trial outside the repository for now. I'd suggest a tally option in `replay.exe` so his next records can be measured by one command.
6. Shall the long job be rerun in full with this bot, instead of relying on the replay shortcut?

One small thing: in the offscreen pictures, every ring the brush draws loses its bottom pixel row. It looks like the software renderer, not the game's own GPU renderer, so I left the brush alone.

The trial programs, tables and pictures are in `%TEMP%\wickstand-ch28\trial`, with the pictures under `shots`. The job's runs are in `%TEMP%\wickstand-ch28\job`.
