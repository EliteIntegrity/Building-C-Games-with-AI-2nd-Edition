# The Part 6 Look Check's Report

30 November 2026. A fresh instance, from `look-check-brief.md`, the check that `kit/look-check.md` gives for each part's end, run on Wickdown at `aa22c95` and Wickstand at `2d6b4e9`. It changed nothing. The lead looked at the title's pair and its crop, and at Wickstand's crash-log titles, before acting, and found both findings true. It sent the title, the chosen pace and the phone's Full Screen to one small job on Wickdown, and the crash-log line to one on Wickstand. The harness's counters: 174 tool uses, about 53 minutes and 328,931 tokens. What it said, word for word:

---

No look the owner approved has been undone, in either game. The one thing that reads a little worse is Wickdown's new title, and Wickstand's new crash-log line is too wide. I changed nothing: both repositories are still clean at `aa22c95` and `2d6b4e9`.

## Wickdown (pilot at `aa22c95`)

**Build used:** neither a Debug build nor the release folder. I used the seeded picture program the references were drawn with, built with `windows-release` in a scratch clone. It compiles the game's own sources (plus Chapter 30's new `DebugFightSaves.cpp`) and names data, font and pictures by full path, as Debug does, so it draws from its build folder. The phone page is the clone's own `web` build, shown in Edge, headless and muted.

**What's unchanged:**
- Eight screens are identical to the pixel: the map, reward, camp, mend, trader, discovery, journal and run's end.
- Every fight differs only in the drifting dust and lamp embers, plus the health-word outline the end boxes added on purpose. The words on the table (help lines, aim line, Undo's reason, "Arrived", the enemy bubbles), the blow's effects and the Dark are all as approved.
- The won and lost boxes and the health bars match the end-boxes pictures.

**What's drifted:** one thing, the title. Chapter 30 put its six buttons in one dark framed box. It's tidier, but the box spans about three-quarters of the screen's width and covers the painting's shaft, the lower rope and the lower chalk arrow, the "chalk marks" the story tells the player to follow (`crops\title_chalk_arrows.png`). All six buttons are alike, so New Expedition no longer stands out as the way in.
- **What I'd do:** it's your call, since Chapter 30's brief asked for the framed box. I'd keep the frame and grid but let the painting through: a fill at about half its darkness, or no fill, and move the story back down the 14 units it rose.
- **Size:** about 5 to 20 lines in `TitleScreen.cpp`. No button moves, so the title's test and the browser check's clicks stay as they are.

**The new settings and log screens:** they belong beside the rest. They use the end boxes' double brass frame, the leather buttons and the same text sizes. Both match their builder's pictures to the pixel, on Windows and on the phone. Two small optional points, neither of them drift:
- On the phone title, Full Screen floats alone above the box. Moving it is about 5 to 10 lines.
- The chosen pace is drawn as a flat plate, which elsewhere means "not available". Marking it as lit is about 5 to 10 lines in `SettingsScreen.cpp`.

**What reads better:** everything on the title in one place, with the version in its corner; settings on a page of their own; and the expedition log, which the browser page now fills, where the builder's page showed it empty.

## Wickstand (main at `2d6b4e9`)

A parallel agent did this half; I checked its run-end pairs and the crash-log title myself.
- **What's drifted:** nothing.
  - The same runs reach the same fingerprints: seed 7 `ccebdf3111fac1aa`, John's win `941987c0f244d3e1`, the bot's fall `8a8076c6b982ed03`.
  - Seed 7's title differs from Chapter 29's only in the new version corner.
  - The run's end matches the fix at `f3cf740`.
- **What reads better:** "Version 0.5.0", small and dim in the title's corner.
- **What I'd do:** the crash-log line is 1,014 of 1,280 pixels wide, in capitals including the path, so it breaks the title's narrow centred column. It's optional and only seen after a crash. Splitting it into "Last time the game stopped on an error." and "Its log is …" would take about 15 to 25 lines in the look's files and its test, and no recorded run changes.

Nothing was downloaded, nothing went to the Desktop, nothing in `C:\_tools` changed, and the work used at most 6 processors. Each game's folder has its pairs, a README, a pixel-difference report, the extra pictures and the tools that drew them:
- C:\LCPPBBG\WITH AI\evidence\ch31\look-check\wickdown
- C:\LCPPBBG\WITH AI\evidence\ch31\look-check\wickstand
