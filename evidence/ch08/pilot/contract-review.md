# The Review of the Contract, Chapter 8

19 November 2026. The lead's review of the contract in `contract-report.md`, in the reader's place, before it was committed.

## The Quick Look

- **Eight files changed and eleven new,** as `git status` shows: the library, `docs/DATA.md`, the three data files, `src/content/Load.h`, six test files with their helpers, and the build and include lists. There's no code behind `Load.h`.
- **44 new test cases** in six files, each under 500 lines, so 117 in all with the earlier 73.
- **Every name in the brief is there,** in `Load.h` and in the data's fields and words.
- **The shared headers changed in three places,** and the report named each one: `Catalog.h` loses the two functions the brief sent to the data, `MAX_LIGHT` moves to `Effect.h`, and `Hash.h` becomes shared, so the content part can use the rules' own hash.

## Its Choices

All stand. Two are worth a sentence in the chapter:
- **It wrote the data files itself.** The brief didn't say who should, and the tests check the real data against the design, so the data is part of the contract. That changes the builder's brief, whose first job in the first build was to write them.
- **It made the architecture's text check a loader rule.** Every number in a card's text must be one of its effects' numbers, so a card can't say "Deal 6 damage" and deal 5.

## Its Proof

A throwaway loader passed all 117 test cases and the golden record's hash with every card loaded from JSON, and 12 planted mistakes were each caught. It was kept outside the game's folder and isn't committed.

## Its Decisions

Yes to all four of its recommendations, in `contract-followup-1.md`. One needed a change: `Record.h`'s comment promised a fingerprint in Chapter 8 that won't come until the run's record in Chapter 16, so the comment was fixed before the commit.

The shared hash is the one to remember. In the first build, the content part's builder couldn't reach the rules' hash and wrote a second copy, which Chapter 12 found as a duplicated helper. Here the contract writer asked first.

Committed as `cec4f87`, "Add Chapter 8's contract and nlohmann/json".
