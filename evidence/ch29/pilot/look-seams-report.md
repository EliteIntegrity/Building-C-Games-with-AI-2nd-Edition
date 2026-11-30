# The Look's Seams Builder's Report, Chapter 29

29 November 2026. A fresh builder, from `look-seams-brief.md`, after the lead merged the four look jobs into `pilot` (`e2e9c46`, `c3cb80f`, `cdeac82`). The lead looked at the new pairs and committed its work. The harness's counters: 224 tool uses, about 52 minutes and 487,866 tokens. What it said, word for word:

---

I've finished the seams pass and the last of the look, within the three hours, and nothing is committed. `.\check.ps1` passed in 25 minutes: all four presets (windows-debug, windows-release, windows-asan, web) built and every check passed, and the browser check passed in Edge. It ran at 11 processors while one picture program ran beside it. No golden record or batch changed.

## What the merge had hidden

One real failure: `docs/MAP.md` had no line for Job 4's `LampTests.cpp`, so the docs check failed on the merged `pilot` until I wrote the map again.

I also wrote tests for each of the four meeting points you named. They all passed on the merged code, so nothing else was hidden:
- **Aim line beside the bubbles:** for one, three and five enemies and The Unlit, in practice and in a run, aimed at each enemy in turn, the line never covers any next move, name or Undo's reason.
- **Bubbles over the darkened figures:** they're drawn after every figure and the lamplight, looking the same at Light 6, 2 and 0.
- **Cave's life under the lamplight and shade, lost dialog over it:** after a lost fight, every speck and spark is under the dim and the dialog, the dust keeps moving, and no new embers rise.

The help lines are already checked against the bubbles by Job 6's own test.

## What I changed (a failing test came first for each)

- **Light that adds:** with your OK, `Canvas.h` gains `addGlow()`, which adds its light instead of blending. The recording canvas marks such a glow as one that adds, and a new pixel case in `CanvasShapeTests.cpp` holds that it never darkens what's under it. The real canvas draws it with SDL's adding blend. The embers and the sparks now use it. I rewrote the hash list (178 files).
- **Blows land on the creature:** `TableBlows.cpp` now aims at the middle of the painted figure (the caver is still hit at the chest). The Pale Crawler's blow now lands on its body.
- **Sparks only from the caver's tools:** a blow now records whether the caver struck it, and sparks need that. The Swarm Mother's sting throws grit but no sparks.
- **The tidy-ups:**
  - The shade is drawn from `CardTable::draw()`, right after the lamplight.
  - `Icons.h`'s comment on `drawPips()` is fixed, and `TableDraw.h` now mentions the figures' tint.
  - The unused `compact` field is gone from both `BubbleBox` and `EnemyParts`, since nothing read either.
  - Undo's reason is centred at x 640 like the help lines.
  - The card back's diamond sits below the pile's name, so "Draw" no longer crosses it.
  - The reward's and the trader's cards in `RunDraw.cpp` have name banners colored by kind, using a new `cardBanner()` in `Cards.h`.

The new tests are in `tests/screen/table/SeamTests.cpp`, `SeamLayoutTests.cpp` and `SeamHelpers.h`, plus `tests/screen/run/RunCardTests.cpp`. I updated Job 5's sparks test for the caver-only rule. The READMEs, `docs/ARCHITECTURE.md`, a new `docs/DECISIONS.md` entry, the handover and the map are up to date; the handover says the look's jobs are merged and Part 6's settings come next.

`tests/contracts/CallText.cpp` is also a contract file, and it was outside your OK, so I left it alone. As a result, a failed test's message doesn't say whether a glow adds.

## The pictures

They're in `C:\LCPPBBG\WITH AI\evidence\ch29\pilot\look-after`, with a README comparing the two screen by screen and the tools that made them. All 21 of the survey's pairs are there, the phone too. The first build's halves are cut from the survey's own pairs, since that build hasn't changed. I added two pairs of the book's game before and after this pass, showing the Pick Swing landing on the Crawler.

**Where the first build still reads better:**
- Its smaller bubbles leave room in a fight with five enemies.
- Its pale stretch for damage to come never crosses the health words. Ours is a pale line, and it can cut through "health" or "50".
- Its Stamina ring sits beside the hand.
- Its aim line says "click above your hand".
- Its lost-fight dialog has a finer frame and says where Continue leads.
- Its run screens are framed, which was Job 7, not done.

**Where the book's game reads better:** words that can be read on a phone, the lit target and aim line, the piles' counts, a lost dialog that leaves the winner in view, and the reward, trader and mend cards.

My scratch work, including the test logs that failed before each change, is in `%TEMP%\wickdown-seams`.
