# The Review of the Contract, Chapter 11

19 November 2026. The lead's review, in the reader's place, of the contract in `contract-report.md`, before it was committed.

## The Quick Look

- **Four new shared headers** with the brief's names, `Status.h`, `Trigger.h`, `Perk.h` and `Find.h`, and the brief's additions to six more, each added at the end.
- **101 new test cases** in ten files, 230 in all, with no code behind the new declarations.
- **`docs/DATA.md` and the data** gain `finds.json`, with the design's eight finds, and the Drip Bat's frenzy.
- **`RULES_VERSION` is 2,** since the Dark's extra damage changes how an old fight can replay. The golden records changed only in their version line, and their hashes still hold, since the golden fight never reaches the Dark.

## The Earlier Tests It Changed

A contract writer changing old tests needs a second look, so each change was read against its reason. All were forced by something the brief asked for: Gear and Heal became words the data accepts, so the Chapter 8 tests that used them as wrong words now use "Gear" and "punch". The new fourth file joined the lists of files. And the frenzy changes what one of our own Chapter 8 fights deals, since the surviving bat now gains Might. None weakens what a test checks.

## Its Proof

A throwaway implementation passed all 230 test cases, the book's tests, the include check and the runner check, in Debug and in Release. Of 36 planted mistakes, the tests caught 35, and the 36th changed nothing anyone could observe.

## Its Decisions

Its choices on the order of moments, triggers and numbers all stand. Of what it couldn't settle, one needed a decision now. The design's Glowstone acts when the Light drops to 3, but the rules had no way to tell a drop from a rise, so a free Trim the Wick from 2 to 3 would have given 5 Guard every turn. That's the chapter's subject exactly: two features meeting in a way neither one shows alone. `contract-followup-1.md` added a moment for the Light falling, with tests that a Trim doesn't wake the Glowstone and the lamp burning down does. The first build settled the same question the other way, by changing the find's text to "becomes 3". The frenzy's "another enemy dies" waits for Chapter 18, when bats first fight beside other enemies.

Committed as `88af468`, "Add Chapter 11's contract".
