# The Review of the Contract, Wickstand's Chapter 11

19 November 2026. The lead's review, in the reader's place, of the contract in `contract-report.md`.

- **The quick look:** the brief's names are there, with two events more, each with its reason, and two new test files of 49 cases. The proof was a throwaway that passed everything but the golden runs, whose fingerprints change with the bats, as they must. The game's version went to 0.4.0.
- **The meetings** are each tested, the dodge promise among them, across six run times and eight bearings.
- **Its four design questions,** decided without changing the contract:
  1. **The 160-pixel limit wins over the light's edge.** A bat the player can't see can't be dodged, so staying on the screen comes first. A brighter lamp pushes bats off until the limit, and beyond it they circle inside the light.
  2. **Eight bats queue for their turns,** so late in a run a swoop comes every 2 seconds or so. That pressure belongs to the last minutes, and the balance runs will say whether the bats' share of the damage holds.
  3. **Whether the pick makes swoops too easy** is the balance runs' question too.
  4. **No golden run reaches a ring.** One will come with the bot, which can survive to 2:30.

  The builder's brief asks for the first two as entries in `docs/DECISIONS.md`.

Committed as `04e9baa`.
