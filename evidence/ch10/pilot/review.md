# The Review, Chapter 10

19 November 2026. The lead's review, in the reader's place, of the builder's work in `builder-report.md`.

## The Quick Look

- **Nine files in `src/content` changed, and one document.** The changed files gained 426 lines and lost 656. Nothing in `tests`, `data` or the contract's headers changed, so every test is the one that passed before.
- **The content part is 1,588 lines,** down from 1,818. Its front, `Load.h`, and the problems' words are untouched.
- **`docs/ARCHITECTURE.md` changed in four lines,** at the follow-ups' word: the content part's estimate rose to about 2,000 lines, and the game's total to about 11,000, so the document adds up again.

## The Checks

From a clean build of each preset, by `runs\checks.ps1`, with no warnings: CTest's four checks pass, the test program runs the same 129 test cases, and the golden record replays to `a3e1d7c3cb4d6575` in Debug and in Release.

## The Proof That Nothing Changed

A change that should change nothing is the hardest kind to read, since the tests passing only says the tested cases didn't change. The builder went further without being asked. It built the old and the new content part side by side and ran both on 175,881 versions of the data, good and broken, comparing every problem in order, the tuning, the fingerprint and the catalog. They agreed on every one. Its source is kept in `content-check`.

## The Decisions

- **The size estimate** rose rather than the code being cut further, since most of what's left is DATA.md's own rules and words.
- **Left as they are:** a field name with a NUL character in it is cut short in a problem's words, the two short loops in the card and enemy readers stay until finds arrive, and Chapter 9's two `quoted()` helpers stay.

The first build's two jobs for this chapter had no counterpart here, so there's no second check: its runner was near the size limit where this one isn't, and its caps on the data's numbers were already in this game's contract. Its cap on `times` was 10, where this game's is 999. The design leaves that open, and no card hits more than a few times.

Committed as `67b5d03`, "Make the content part smaller, doing exactly what it did".
