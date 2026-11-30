# My Review, Chapter 24

14 November 2026. The browser build, under John's sync-then-patch rule. A web builder changed only what's the web's, and wrote up what it needed from the shared code. A second builder made those changes, as the parts' owner would, and the web builder took them up. Three rounds of the web build, one of the shared code, one fresh review, and John in his own browser.

## The Contract

My contract, `docs/WEB.md`, says what the build must do, not how. That covers the title after no more than 15 MB, measured, a run to the boss, and a saved run carried on after a reload. It also covers sound from the first click, full screen from the button, the note to turn, and Windows exactly as it was. It also draws the line around what's the web's: the platform's browser files, the web preset, the page and the scripts that make the copies. When the web build needs a change elsewhere, it doesn't make it. It writes it up.

## The First Round

The web builder met every result on the list in its first round. The title showed after 9.46 MB, the 98 paintings shrank from 130 MB to 1.9 MB as smaller copies, and the runner in Node replayed every golden record to the Windows hashes. Its report is `report.md`.

- **It wrote up eight needs in shared code,** each with how it showed the need. They were exactly the places where the shared code assumed a computer with files: a missing picture remembered as missing for good, a place's music looked for only once, and records saved that a browser can't keep.
- **One thing I didn't keep.** To get pictures and music into the game without touching shared code, it replaced two of SDL's own functions in the browser build, at link time. It worked, but it hid what happened, and the platform layer exists so the shared code calls an interface instead.
- **I judged it in the browser pane,** with the game's volumes set to zero first, so nothing played on John's speakers. The title waited in the Dark, lit at the first click, and a fight played, laid out right. I found one gap: when only the screen's pixel density changed, the game didn't fit itself again until a reload.
- **John tried what only a real browser shows** (`john-browser.md`). Nothing played before the first click, the Full Screen button worked, and Escape in full screen left full screen and nothing else.

## The Shared Code

My decisions went into a contract commit on a branch of their own (`1408a88`). The main one was a new interface, `src/platform/Assets.h`: whether an asset is ready, a request for it, and a decoded picture. A second builder made the shared changes from `brief-shared.md`, each with a test first, and its report is `report-shared.md`. The changes were these:

- assets through the interface, looked for again and let go
- the runner's records kept off a browser
- the title's music with its first click
- Escape quitting nothing where it can't
- every `switch` naming its cases

It also turned on Visual C++'s warning C4062, so a `switch` that would stop the browser build now stops the Windows build first. It merged into `main` as `5d670fc`.

## The Sync

I committed the web builder's first round and merged `main` into it. One clash, in the build's warning flags, I settled by keeping both sides. Then the web builder took the shared code up (`followup-1.md`): the browser's side of `Assets.h`, no stand-ins for SDL's functions, clang's switch warning on, and the page telling the game when the pixel density changes. A run carried on after a reload came back exactly as left.

## The Full Read

A fresh reviewer read the whole chapter, from `review-brief.md`, and its report is `review-report.md`. It found no bug on Windows.

- **Its must-fix was mine.** When I merged `main` into the web branch, I made the contracts list again before committing the merge, so git's history didn't yet hold the shared branch's contract commit. The list lost `Assets.h`, and with it the protection. I made the list again after the merge (`81049b5`).
- **One browser bug:** a place's music that failed to download once never came.
- **The paintings' copies** were made for at most twice the game's units, so a 4K screen stretched them. The contract now says three screen pixels to a game unit (`47b79ec`).
- **Missing checks:** nothing checked that the downloads carry every asset, that the copies are the right size, or the page's own logic.

The web builder fixed them in its third round (`followup-2.md`), and added the three checks, each shown to fail on the old page. I ran the web build and its four checks myself before merging, and they passed.

## The Merge

The web build merged into `main` as `be69a81`, and the contracts list, made after the merge this time, matched. Two of the project's own checks didn't yet know the new `web/` folder: the lengths check, which I'd already widened (`6094e39`), and the names check, which I widened to every folder at the project's top (`ebfe57e`). The standing orders and the handover are in `6d67262`.

## For the Book

- **Judge by results, then read how.** The first round met every result on the list, and it still had a workaround I wouldn't keep. Results come first, but they aren't the whole judgment.
- **Sync-then-patch shows the seams.** The web builder's eight requests were exactly where the shared code assumed a computer with files of its own.
- **Make a generated file again after the merge, not during it.** The contracts list is made from git's history, and in the middle of a merge, that history is half of what it will be.
- **A check written for the project as it was can miss the project as it is.** Both the lengths check and the names check knew only the folders that existed when they were written.
- **Some things only a real browser shows.** The browser pane plays sound without a click and never goes full screen, so John's own browser settled them.
