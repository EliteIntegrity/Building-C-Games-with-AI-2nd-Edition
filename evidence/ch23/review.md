# My Review, Chapter 23

14 November 2026. The first chapter of Part 4, built from the plan John approved that morning ("[...]"). One fresh builder did it in its own copy, `game-platform`, on the branch `platform`, from `brief.md`. Its report is `report.md`.

## The Contract

My contract is `docs/PLATFORM.md`, the platform's rules, and four headers. The platform's `Files.h` gains reading, and `Browser.h` is the one place that knows it's a browser. The screens' `Device.h` is what the computer allows, and `Screen.h` gains `leave()`. Seven tests try the screens' side. On the code as it was, with the title given a device it ignored, six failed for their reasons, and the one for Windows passed. A throwaway version in my scratch folder passed all seven, and all 560 test cases.

The tests caught one thing on their own. On the old title, a first click where Try a Fight sits started a fight. In the browser, that first click must only light the lamp.

## The One-Minute Look

- **What changed:** 44 files, 5 of them new, and no contract file. The title's file was split first, as the brief asked, before it grew.
- **The handover worked.** The builder did the handover's first task, explaining back how the rules work, at the top of its report, and then did the brief. Its explanation was right.
- **It tried the real game, not only the tests.** It wrote a scratch driver that runs the game's own code and feeds it SDL's events, and checked Windows played as before. Alt+Enter still switched, and a saved run came back after a restart. Its driver and its pictures are kept here.
- **It left notes for the browser build,** such as starting in a frame, since a page can't open full screen. They go into Chapter 24's brief.

## The Full Read

A fresh reviewer read the work before it merged, from `review-brief.md`, and its report is `review-report.md`. It found no bug in the builder's code, and nothing to mark must fix.

- **Its first finding was my contract's mistake.** My rule showed the note to turn for any window taller than it's wide. On Windows, a window snapped to half the screen is that shape, so the game stopped playing there. On a monitor turned upright, the game opened full screen onto a note no click could get past. The reviewer showed it by running the real game at 958 by 1000. John's decision was about phones, so the note now shows only where the device asks for it, which is the browser.
- **The saves check was too narrow.** It caught the contract's list and little else: the reviewer planted 16 other ways to write a file, and it named none. Worse, a plain `fopen` can't even compile under this project's warnings, so that half of the rule stopped only code that couldn't be built.
- **Smaller ones:** no test held `leave()` reaching the screens underneath, three screens didn't pass it on, and the table's tip came back as the log or a pile closed.

My decisions went into a second contract commit, `3373e7a`. The builder's two calls stand: the waiting title keeps its ornament, and Escape still closes the question about replacing a saved run. The saves check now catches every way the reviewer found, with cases of its own. And in the browser, the game itself won't save the runner's records, so it can't say it did. The builder fixed the rest from `followup-1.md`, each with a test that failed first, and added a rule check of its own, `leave`. Its report is `report-followup-1.md`.

## The Merge

I committed the work on its branch (`781d8a4`), and my additions to the standing orders (`04da66f`), and merged the chapter into `main` as `6c039fb`.

## For the Book

- **A rule written for one device can break another.** The note to turn was meant for phones, and it stopped the game in a snapped window on Windows. Only running the real game at that size showed it.
- **A check is only as good as its list.** The saves check passed everything it wasn't told about, and the one write it was told about couldn't compile anyway. Cases of its own now show what it catches.
- **The handover's first task proves itself.** A fresh builder explained the rules back correctly before touching anything, as the handover asks, and its report shows the understanding the job needed.
- **Try the program, not only the tests.** The builder's scratch driver ran the real game with real events. That's how it saw the settings, the saves and full screen work on Windows, and how the reviewer saw the note block it.
