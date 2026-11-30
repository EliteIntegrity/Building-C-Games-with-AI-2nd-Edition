# Golden Runs

For chance you can test: [runs] that come back from their seed on every
build, and golden records that each build must replay to a saved
fingerprint. Made from the briefs and standing orders for Wickdown and
Wickstand in Chapter 7 of *Building C++ Games with AI*, with their game
details turned into blanks.

---

For the contract brief:

> [Runs] that can be tested: the same seed, [input] and choices must give
> the same [run], on every build and computer. A [run] can be recorded,
> as its seed, [its input] and its choices, and replayed to exactly the
> same end, which a fingerprint of the whole [run] proves. Keep a few
> golden runs in `tests/records`, each named after what it shows, with
> its fingerprint beside it. The fingerprints can't exist before the code
> does, so a golden test with no fingerprint saved should fail with a
> message saying what to save and where, once every other test passes.

For the builder's brief:

> Once every other test passes, save each golden run's fingerprint, as
> the golden test's message says.

For the standing orders:

> A job that changes play on purpose saves the new fingerprints and says
> so in its report. A job that shouldn't change play leaves them alone,
> and their passing proves it didn't.

---

- Fix the random numbers and the hash in code of your own, never a
  library's choice, with a stream for each use.
- Replay the golden runs in every build the game ships in.
- A changed fingerprint is a bug or a decision, and the decision is yours.
- Build before you trust the tests: a failed build leaves the old ones.
- Check chance's rules over hundreds of seeds, and that each rule bites.
