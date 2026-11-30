# The Review, Wickstand's Chapter 11

20 November 2026. The lead's review, in the reader's place, of the builder's work in `builder-report.md`, against the contract committed as `04e9baa`.

- **The quick look:** none of the contract's headers or tests changed. The bats' code is in a new `bats.cpp`, the rings and pairs in `spawning.cpp`, with only the rules' own `measures.h` and the look's private members besides. The five golden runs have new fingerprints, saved once every other test passed, as the contract's writer said they must be.
- **The checks,** from a clean build of each preset by `runs\checks.ps1`: no warnings, and CTest's three checks pass in Debug and Release.
- **The proof beyond the tests:** a scratch program played 48 whole ten-minute runs, about 3.5 million steps, and the bats kept every rule throughout: one in its tell or swoop at a time, none in the wall, none circling past 160 pixels.
- **For the balance runs:** the pick fells bats so often that they dealt only 4 to 15% of the caver's damage, where the design aims at a quarter to a third. That's a tuning question, and the bot will measure it properly.
- **A slip:** its preview program wrote its pictures outside the game's folder, into the session's scratchpad. They're kept here, in `preview`.

Committed as `6314de7`.
