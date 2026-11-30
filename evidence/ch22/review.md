# My Review, Chapter 22

13 November 2026. One fresh builder did the chapter's job from `brief.md`, in its own copy, `game-docs`. Another fixed Codex's review at the same time, in a copy of its own. A usage limit stopped it just before its last step, and it carried on once the limit reset. Its report is `report.md`.

## What the Checks Found on Their First Run

- **The map check, 17 problems.** Eight parts had no README, eight `.cpp` files didn't open with a comment, and there was no map.
- **The names check, 6 problems,** all in `AGENTS.md`. Three were folders named from the wrong place, and three weren't the project's names at all: a picture's name, a folder only the build makes and a test's name that CMake makes.

## The One-Minute Look

- **What changed:** 73 files, and 12 new ones. The standing orders, `AGENTS.md`, went from 793 lines to 242, and what they said about each part moved into that part's README. The map, `docs/MAP.md`, lists all 346 source files, and the check made it. The check itself is two scripts, `tests/CheckDocs.cmake` and `tests/DocsNames.cmake`, split to keep under the 500-line rule.
- **Code:** none. All 70 source files it touched changed in their comments only, which I checked line by line.
- **Contracts:** 18 contract files changed, and the contracts check failed. That was my brief's doing. It asked for an opening comment on every header whose first comment described only its first type, and on every `.cpp` file without one, and some of those files are contracts. The builder didn't update the list or work around the check. It stopped, named the 18 files, and left the commit to me.
- **A bug in my own check.** The builder found that the include check, run by hand with the folder given as `.`, checked no files and passed. CTest gives it the full path, so the one command was never fooled. I fixed it in my contract commit, as the contracts check already does it. From `.`, the old check counted 0 files, and the fixed one counts 346 and fails on a bad include.
- **Two choices to confirm.** The names check doesn't count Markdown files as code, so a README can't vouch for its own names, and a path must match a file's capitals. Both were right, and I wrote them into `docs/DOCS.md`.

## The Full Read

A fresh reviewer read the work before it merged, from `review-brief.md`, and its report is `review-report.md`. It found nothing to mark must fix. To show nothing was lost, it split the old `AGENTS.md` into sentences and searched the new documents for each one.

- **The check had two latent holes.** A line opening with three backticks of code font hid the rest of a document from the names check, and a header's first comment was looked for after its last `#include`, wherever that was. The reviewer proved each with a small project, and neither touched today's map.
- **Five first comments described the game before the run and the paintings,** such as "The game until the run arrives". The map now prints them, which is how they showed.
- **The handover's first task ended with a stop.** Any builder with a brief would have explained and then waited for a reply.
- **Six findings were mine to decide.** An `#include` line's comment may go on to indented lines, and `docs/DOCS.md` now says so. The rules' version is in `Record.h`, a contract file, not a shared header. The contract holds only the libraries in `third_party` that its list names. Three more headers get opening comments, which made 21 contract files. A builder working alongside others reports what it learns about a part, unless its brief names the README. And a builder with a brief puts its explanation at the top of its report, then does the brief.

The builder fixed them all, in `followup-1.md` and `report-followup-1.md`.

## The Merge

I committed the work on its branch: my contract commit for the 21 files and my own two (`5326658`), the list, and the rest (`3781bf4`). Then I merged `main` into it, which had Codex's fixes and the mended card's mark by then. Only the contracts list clashed, and the check wrote it again, as it did the map. The builder brought the documents up to date with what `main` had brought (`followup-2.md`). I brought the handover's "What's Under Way" up to date myself, as the new rule asks of every session, and merged the chapter into `main` as `56706d1`.

## The Explaining Session

The plan's last step for the chapter. A fresh instance read only the handover, the standing orders and the READMEs, with no code. It wrote John an account of one turn on the card table, from the brief in `explaining/brief.md`. It's `explaining/explanation.md`, and it ends with the 12 places where it would have had to guess. A second fresh instance then checked every claim against the code, in `explaining/check.md`.

- **192 of its 205 claims were right,** and both of its careful guesses were too: one End Turn carries the fight to the next turn, and a second card can be played while the first plays out.
- **The 13 wrong claims each trace to a document.** The worst was the handover's own line that the rules hand back "Events and a View". In fact the rules' `apply()` says only whether a choice was made, and the table finds the new events in the fight's list. The architecture also called a Choice "a short line of text", which is only how a record writes one. And it said the table waits until everything has played out, when the cards work again as soon as the new turn's banner shows.
- **The documents are thin in three places:** what the rules hand the rest of the game, the order of a turn, and the sounds, of which the documents named 7 of the 40 cues the table plays.
- **Two of the wrong words were mine,** in the contract. The design's "gain 3 Stamina" reads as adding 3, though the game has set it to 3 since Chapter 6, and the art list said every picture darkens with the Light, though the cards stay lit. Both are fixed in `ff0943f`.

The builder filled the gaps from `followup-3.md`, and its report is `report-followup-3.md`. Among them is a table in the screens' README of which event plays which of the 40 sounds. I brought the handover's "What's Under Way" up to date as I merged, and the chapter's last merge is `2d078e2`.

## For the Book

- **A brief can ask for a contract change without saying so.** I asked for comments on files I'd forgotten were contracts. The check caught it, and the builder asked instead of updating the list. The owner should know which files are contracts before writing the brief.
- **A check should say what it checked.** The include check said "0 includes in 0 files", and that's how the builder saw that it had checked nothing. A check that only says "passed" would have hidden it.
- **Publishing the comments shows the stale ones.** Nobody read the first comments until the map printed them all in one place. Then five wrong ones were plain to see.
- **Prove that nothing was lost, don't hope it.** The reviewer checked the slimmed standing orders sentence by sentence against the old ones.
- **Test the documents with a reader who has only them.** The explaining session found what two reviews had missed, because it couldn't fall back on the code. Its guesses showed where the documents were thin, and its mistakes showed where they were wrong.
