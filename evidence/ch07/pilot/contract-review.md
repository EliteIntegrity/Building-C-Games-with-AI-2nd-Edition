# The Review of the Contract, Chapter 7 (Pilot)

18 November 2026. The lead's review of the contract in `contract-report.md`, before it was committed.

## The Quick Look

- **Twenty files:** ten changed and ten new. The new ones are the book's three given files, copied unchanged, `View.h` and `Record.h`, five test files and the golden record's folder. It wrote no code behind the new declarations.
- **The build:** the game and the runner link, and the test programs stop at exactly the ten functions the builder writes, which the report names.
- **Every name in the brief is there.** Where the brief was silent it chose, and listed 13 choices. All stand. The one worth a sentence in the chapter is the first: it gave the View a header of its own, so the bot can include it without the fight. The book's lead had put the View in `Fight.h`.

## Its Proof

As in Chapter 6, unasked: a throwaway version of the code passed all 73 tests in Debug and Release, and the book's 12 Chapter 6 tests too, and its tests caught all 22 mistakes it planted. Then it deleted that code.

## Its Two Decisions

1. **Who saves the golden hash.** The hash depends on how the code writes the fight out, which the contract rightly leaves to the code, so it can't exist before the code does. The book's answer is the same as its own build's: the builder's first passing run makes it, the builder saves it, and the reader commits it with the work. From then on it's part of the contract, and a change to it is a decision. Nothing needs sending back, since the golden test already prints the hash and where it goes.
2. **The rules version,** a single number where the architecture has two: it stays a single number, as the book's own contract has it. A later chapter changes it if it needs to.

The four things it couldn't settle are all later chapters' to settle, and it named the chapter for each.

Committed as it stands, as "Add Chapter 7's contract".
