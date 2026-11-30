# The Inspection of the Long Job, Chapter 28

28 November 2026. A fresh instance, from `inspection-brief.md`, on the long job that ran from 23:04 to 01:48 with nobody watching. The harness's counters: 67 tool uses, about 33 minutes and 238,421 tokens. Its recounts are in `inspection`. What it said, word for word:

---

The overnight job's numbers can be trusted as counts. Every check it says it made holds when I redo it from the files, and none of my recounts differ from it by a single digit. The game verdicts are another matter: three things can't be believed as settled: Gaff Hook's "worse", about ten other Wickdown verdicts near the line, and Wickstand's "yes" on its win aim.

Nothing in either repository or in the job folders changed: both repositories show no changes, and no file in the job folders is newer than the night log. My recounts are in `%USERPROFILE%\AppData\Local\Temp\longjob-inspection-28nov`, and the scripts are in my scratchpad.

## What I checked, and how

**Both jobs used the same tools that are built in the repositories now.** Each job's copied tool has the same hash as the Release build. The repositories are at the commits the jobs name (701f4d6 and ba104ef), and Wickdown's copied data is the same as `data/`.

**Wickdown, all 166 batches, from the files:**
- Every batch has its folder and `done.txt`, with no `.playing`, `.failed` or `playing.txt` left over.
- Each batch has 20,000 records, and `runs.txt` holds seeds 1 to 20,000 in order.
- No run was stuck or endless, and every summary adds up.
- Each `numbers.txt` starts with its summary lines. Its "lost on" lines match `runs.txt` level by level, and its silver adds up.
- I recomputed all three targets for every batch, and they match.
- Every card batch has the base batch's data fingerprint, and each find batch has its own.
- Every never batch took its card 0 times. For the 18 cards the bot never picks itself, the never batch's `runs.txt` is byte-identical to the base batch's.
- I recounted all 95 judgments seed by seed from the two batches' `runs.txt`. All match, and so do the 95 rows of `results.txt`, notes included.

**Wickdown recount:** I copied six batches (base, never and take for Lantern Swing and for Gaff Hook, and find-seep_flask) and ran `runner numbers` on the copies.
- All six `numbers.txt` files are byte-identical to the job's. That also replays 120,000 records to their hashes.
- `runner compare` on the three pairs matches the job's judgments exactly.
- I replayed 14 more records with `runner run` and played 110 seeds again with `runner batch`; all match their lines.
- The first 10,000 seeds reproduce Round 2's numbers exactly: base 2,118; Lantern Swing 263 to 194; Gaff Hook 265 to 220.

**Wickstand, all 26 batches and 260 parts:**
- Every part's first line names the right lean and card mode, by version 0.5.0.
- Each part has seeds in order with 100 records, and its closing line adds up, with 0 runs still going and 0 crashed.
- My recount of all 26 rows and all 12 take/never pairs matches `results.txt`.
- I replayed 12 records with `replay.exe`. Each one's end clock is the time on its summary line.
- I played those 12 seeds again with `batch.exe`. The records came out byte-identical, with identical lines and fingerprints.
- Seeds 1 to 500 reproduce decision 33's counts exactly: 202 wins with random cards, 252 with the bot's rules.

## What doesn't add up

Nothing in the counts. Two small points:
- Wickstand's summary lines carry no fingerprint, so its records can't be replayed "to the hash on their line". I checked the end clock and a fresh play instead.
- `running.lock` is left in both folders. It's harmless, since the lock is an open file handle, not the file itself.

## Wickdown against its targets

| Target | Result | Met? |
|---|---|---|
| Wins | 4,302 of 20,000, 21.5% (each half: 2,118 and 2,184) | yes, and firmly |
| Losses on levels 9 to 13 | 14,085 of 15,698, 89.7% (10,500 at the boss) | yes |
| No card in 9 of 10 winning decks | highest is Heavy Hammer, 40.0% | yes |
| No card better left untaken | 35 cards worse when taken | **no** |

Of the 35 worse cards, 7 judge the bot by BALANCE.md's own test: the bot played them 0 times (douse, burn_the_oil, magnesium_flash, feel_the_way, night_work, snuff_the_wick, embrace_the_dark). The other 28 judge the card by that rule. Their strength is z, the number of standard deviations, where the contract's line is 2.

- **Plain damage, Guard or Bleed, which the bot counts fully:**
  - crowbar −6.1, double_jack −5.9, heavy_hammer −5.1, lantern_swing −4.8, handful_of_hooks −4.6, feather_and_wedge −3.7, sledgehammer −3.6, shore_up −3.1, splinter −7.7.
  - Near the line: chisel_strike −2.95, gaff_hook −2.7, open_the_seam −2.6.
  - Even the Heavy Hammer: never taking it wins 4,372, against 4,302 for the bot's own picks.
- **Light, Dark or darkening cards:**
  - rockfall −13.1, lamp_oil −12.7, lights_out −11.3, flare −10.7, light_the_way −10.4, unseen_hooks −9.0, by_lamplight −7.6, limelight −7.2, blind_swing −3.8, close_the_shutter −2.2.
  - Every card that moves the Light either way comes out worse.
- **Cards the bot is weak with, by BALANCE.md's own list (draws and Gear perks):**
  - Draws: abseil −10.0, rope_line −8.9, follow_through −5.7.
  - Gear perks: ear_trumpet −18.0, padded_harness −8.4, night_eyes −7.3.
  - The bot's rule of taking Gear is hurting it. Never taking Ear Trumpet wins 4,775 against base's 4,302, and never taking Padded Harness 4,511.

**Finds:** 23 are better to start with, Spare Wick is the same (z −1.6), and **Oil Can is worse** (3,868, z −7.4). Seep Flask more than doubles wins (8,887, 44.4%), now with 0 endless runs.

**What shouldn't be believed as settled:** 10 of the 95 verdicts sit between z 2 and 3, where about 5 would land by chance alone. In 8 of them the two halves of the seeds disagree:
- chisel_strike, gaff_hook, close_the_shutter and open_the_seam among the worse;
- boulder_wall, knife_in_the_dark, barbed_hook and chip_away among the better cards;
- canary_cage and brass_compass among the finds.

## Lantern Swing and Gaff Hook

| Card | Never taken | Always taken | Seeds only each won | z | First half | Second half |
|---|---|---|---|---|---|---|
| Lantern Swing | 4,354 | 4,210 | 522 to 378 | −4.8 | 263–194, worse | 259–184, worse |
| Gaff Hook | 4,298 | 4,213 | 531 to 446 | −2.7 | 265–220, worse at the edge | 266–226, same |

- **Lantern Swing is settled: worse when taken.** That's about 0.7 runs in 100. The bot played it 28,861 times and never ended a turn holding it, so this judges the card.
- **Gaff Hook is worse by the contract's rule, but only just.** It's 0.4 runs in 100, the second-weakest worse verdict among cards the bot plays, and the second half alone says "same". Read it as "the same or a little worse", not settled.

## Wickstand against its aims

| Aim | Result | Met? |
|---|---|---|
| Random cards win 4 to 6 in 10 | 402 of 1,000 (halves 202 and 200) | yes, by 2 runs, so **don't believe it as met** |
| Every upgrade, always taken, wins 3 to 8 in 10 | 11 of 12 | no: **Long Haft, 289** |

- Wickstand's 402 has a 95% range of about 372 to 432, so it sits on the line. Decision 32 also shows the win rate swings steeply with the bot's reaction lag.
- Long Haft's two halves are 139 and 150 of 500. Near the floor are Wide Swing 314, Quick Hands 330 and Hot Wick 332. The highest are Bright Lamp 546 and Second Wind 536.
- **Take against never** (not one of the design's aims): 3 better, 2 same, 7 worse.
  - Better: bright_lamp +13.3, second_wind +11.1, field_dressing +3.7.
  - Worse: long_haft −8.8, wide_swing −6.9, hot_wick −6.8, quick_hands −5.1, light_boots −4.2, lodestone −3.45, heavy_pick −2.08.
  - Heavy Pick's "worse" isn't settled: neither half alone says it (−1.2 and −1.8). Backswing is "same" at +1.9.
  - Never taking Bright Lamp wins only 254.
- **What judges the bot, by decision 33 and decision 32:**
  - The bats' share: Drip Bats deal 0 to 2% of the damage in every part, against the design's quarter to a third. That is the bot's dodging.
  - The base-rules batch (516), which uses the bot's own card rules, not the aim's random ones.
  - The win rate's tie to the bot's lag.
  - Standing still isn't measured by this job.

## What I'd propose

1. **Believe the job's counts.** Use them as Round 3's starting numbers.
2. **Lantern Swing:** Round 2's extra damage (4 to 5) didn't fix it. In Round 3, try 2 Light or 6 damage in a trial folder over 20,000 seeds. Its mended form (6 damage, 2 Light) must rise with it, since `MendedTests` requires the mended card to be better.
3. **Gaff Hook:** I'd not change it on its own. Judge it again after the larger changes, since Round 2 showed a card's verdict moves when the others change.
4. **Round 3's data proposals:** start with the plain cards the bot counts fully: crowbar, double_jack, heavy_hammer, splinter, handful_of_hooks, feather_and_wedge, sledgehammer and shore_up.
5. **The draw and Gear cards:** BALANCE.md's "A second player" rule applies. Wait for a fresh instance's run through `runner show`, or yours, on the same seeds. The cost of the bot's Gear rule (473 wins lost to Ear Trumpet, 209 to Padded Harness) is a BOT.md question for you.
6. **The Light cards:** formally they judge the cards. But ten of them all pointing the same way suggests checking them with a second player before changing ten cards.
7. **Oil Can** is the one find worse than none. **Seep Flask** is the open question from BALANCE.md, now with no endless runs in the way.
8. **Wickstand:** play base-random over more seeds (2,000 or more) before calling the win aim met. Long Haft is below the aim, but the bot doesn't move differently with a longer reach: in `tools/bot/bot.cpp`, its "in reach" distance is fixed at 22 pixels (`kInReach`) and its keep-clear distance at 110 (`kClearRange`). Check it against your runs or a fresh instance's before changing its number.

Everything is in `%TEMP%\longjob-inspection-28nov`:
- `wickdown-structure.txt`
- `wickdown-recount.log`
- `wickdown-halves.txt`
- `wickdown-finds-spent.txt`
- `wickstand-structure.txt`
- `wickstand\replays.txt`
