Write the contract for Wickstand's chamber, and for runs that can be tested: the same seed, steering and choices must give the same run, on every build and computer. As before, write the contract only: the public part of the rules' headers and the tests, with no code behind them.

Read `docs/DESIGN.md`, `docs/ARCHITECTURE.md` and `docs/DECISIONS.md` first, decision 5 especially. This chapter brings in, as the design gives them:
- the chamber, laid out afresh from the run's seed by the layout stream: its wandering wall, its 48 stalagmites, and the two lost cavers, placed so that the caver can always walk to them;
- walking and crowding around the stalagmites and along the wall, so that nothing ever stands inside either;
- the lost cavers' oil, which the caver takes by walking up to them;
- golden runs: a few records kept in `tests/records`, each a seed, its steering and its choices, with the fingerprint its run must reach on every build.

Later chapters build on these names, so your contract must use them:
- `rules/world.h` gains the `chamber`, holding the `wall`, the `stalagmites` and the `lostCavers`, each a plain struct.
- `rules/events.h` gains `OilTaken`.
- `rules/tuning.h` gains the chamber's numbers, each beside the design's words.
- The golden runs' files are named after what each one shows, such as `walk_in_circles.txt`, with the fingerprint beside it in a `.fingerprint` file.

Then write the tests, with real numbers, quoting the design's sentences as before: the same seed lays out the same chamber, and another seed another; the layout's rules hold over many seeds; nothing stands inside a stalagmite or the wall in whole runs; the oil's reach and its 20 pixels; and every golden run replays to its fingerprint. The fingerprints can't exist before the code does, so a golden test with no fingerprint saved should fail with a message saying what to save and where, once every other test passes. Earlier tests must still compile and pass.

When you're done, tell me what you wrote, what you chose that this brief didn't say, what you left for the builder, and anything you think the contract should settle but couldn't.
