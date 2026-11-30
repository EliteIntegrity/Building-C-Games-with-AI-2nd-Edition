Give Wickstand the tools for finding a bug, so that one found in play
shrinks to a seed and a record.

- A dev screen on F1, for us rather than the player. It shows the seed,
  the step and the time, the run's fingerprint, and how many crawlers,
  bats and sparks are out. Its commands set the caver's health, give any
  upgrade, and skip ahead to a time, such as the first ring at 2:30. Make
  each command a call on the run, so a record keeps it and a replay makes
  it too: you have my OK to add them to `run.h`'s public part, each with a
  test written first.
- From the dev screen, save the record so far, so a bug found in play can
  be replayed.
- The replay tool the architecture plans, in `tools/`. It replays a record
  and prints its fingerprint, or the fingerprint at every second of the
  run, so that two runs that part can be compared to find the second they
  part.
- A sixth golden run, made with the skip, that reaches the first ring.

Run `check.cmd` before you tell me it's done.
