# The Documents Builder's Report, Chapter 22

26 November 2026. A fresh builder, from `brief.md`, on `pilot`. The harness's counters at its hand-back stood at 124 tool uses, 352,576 tokens and 3,061,747 ms, about 51 minutes. Its report was found unsaved by the Chapter 22 writer and saved that evening from the builder's session record. What it said, word for word:

---

`.\check.ps1` passed on its final run, after my last edit: "check.ps1 passed: every preset built, and every check passed in each: windows-debug, windows-release, windows-asan." That run took 9.7 minutes, and all 13 tests passed in each preset. The code changes are first comments only: nothing else in the code changed, no contract file was touched, and nothing is staged or committed.

## What I changed

- **The docs check**: I replaced the stand-in in `tests/CheckDocs.cmake` with the check `docs/DOCS.md` describes, in 470 lines. All 20 of its own cases pass, and it takes about 2 seconds on the project.
- **First comments**: 138 source files had none, so each got one or two lines at the very top, above `#pragma once` in a header. No other lines in those files changed.
- **READMEs**: each of the 11 parts now has one with the four headings, listing every file in its folder:
  - `src/content`, `src/game`, `src/platform`, `src/rules`, `src/runner` and `src/sound`
  - `src/screen` and its folders `debug`, `draw`, `run` and `table`
- **`AGENTS.md`**: cut from 692 lines to 199.
  - **Kept:** the rules, the commands, the include table, a short list of the checks, and where to read more.
  - **Added:** a rule to end every session by bringing `docs/HANDOFF.md` up to date.
  - **Removed:** "Who Owns What, in Part 3".
  - **Moved:** what it said about each part went to that part's README. The records and saves went to the runner's README. How a screen is tested, and the book's tests that are expected to fail or are skipped, went to `docs/ARCHITECTURE.md` under "How It's Tested".
- **`docs/MAP.md`**: written by the check with `-DWRITE=ON`, one line for each of the 349 source files.
- **`docs/HANDOFF.md`**: 97 lines, ending with a first task: explain how a card played on the card table becomes a Choice and comes back as Events, naming the files, before changing anything.
- **Names in code font**:
  - **`DECISIONS.md`:** `rules/EnemyName.h` and `rules::enemyName()` (gone, though the check passes the second), the prototype branch and the main branch are now plain words.
  - **`ARCHITECTURE.md`:** `timing.txt` is now plain words.
  - **`AGENTS.md`:** `light_` became `list_`, a member that exists. `heap-use-after-free`, `worm-7.txt` and `mother-7.txt` were rewritten when that text moved.
- **Brought up to date**:
  - **Chapters:** the sound and art are Chapters 20 and 21. I also added Chapters 19 and 22.
  - **Part sizes:** the sound part is now 1,400 lines. I measured and updated every part's size, not just the sound's: the rules are 8,000 lines, not 3,000.
  - **Title decision:** it no longer promises the title's lamp will light layer by layer.
  - **Planned features:** the screenshot mode and the bot are marked as still to come.
  - **Test times:** see below.

## What the check found on its first run

159 problems:
- 138 source files with no first comment
- 11 parts with no README
- 7 names in code font the project doesn't have: `light_`, `heap-use-after-free`, `worm-7.txt` and `mother-7.txt` in `AGENTS.md`; `timing.txt` in `ARCHITECTURE.md`; `prototype` and `rules/EnemyName.h` in `DECISIONS.md`
- `AGENTS.md` at 692 lines
- `docs/HANDOFF.md` and `docs/MAP.md` missing

## What the documents still get wrong, or that you should know

- **Test times**: the AddressSanitizer tests took 516 and 484 seconds here, about eight minutes, not the six the brief gives. So the documents say "six to nine minutes", and "ten minutes or more" for the whole check.
- **No room left in `AGENTS.md`**: it's at 199 of its 200 lines.
- **Merging the run branch will need doc work.** Its two commits not yet on the pilot branch edit `AGENTS.md`, which will conflict with my rewrite.
  - Its new paragraphs on the book's Chapter 16 and 20 tests belong in "The Book's Tests" in `docs/ARCHITECTURE.md` now.
  - In them, `commonOdds` and `fightSilverLeast` are names our code doesn't have, so the docs check will report them.
  - Its new `tests/book/SoundHelpers.cpp` and `SoundHelpers.h` have no first comment.
  - After it merges, the map needs writing again.
  - My other edits to the files it changes are at the top, away from its changes, so they shouldn't conflict.
- **What the check can't catch**: it accepts any word the code has, so a gone name that's also a word, such as `rules::enemyName()`, passes. I fixed the ones I found, but there may be more.
- **Still describes the plan, not what's built**:
  - `docs/ARCHITECTURE.md` still lists a settings screen and a `bot` part that aren't built.
  - `docs/DECISIONS.md` keeps superseded entries as dated history, such as "The game program may use SDL directly, for now".
  - I left the 211 first comments that already existed as they were, and some are long or historical.
- **`docs/DATA.md`**: part of the contract, so I didn't edit it. It passes the check.

Everything is in `C:\LCPPBBG\WITH AI\pilot`; the check is `tests/CheckDocs.cmake`. The first run's full output is `<scratchpad>\first_run.txt`.
