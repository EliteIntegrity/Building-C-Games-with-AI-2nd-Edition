From this job, three builders work on Wickstand at once, each in a working
copy of its own, and `AGENTS.md` says what you own. You're building what
the game keeps between sessions, so that it survives the game changing.

- Write the save that `docs/ARCHITECTURE.md` plans: the best time, the runs
  won and whether the sound is off, in SDL's folder for the user's files,
  written whenever it changes. "A new best!" and the runs won update it.
- Make M turn the sound off and on, with the design's note, and keep it in
  the save. Pausing and carrying on should note their moments too.
- The save names the game's version. A save from an older version is
  still read, keeping what it can, a save from a newer one or a damaged
  one is set aside with a clear message, and the game never fails to start
  because of its save. Test each case.
- Records already name their version, and the replay tool refuses another
  version's with a clear message. Check that it does, with a test.
- Nothing you do may change a run, so no golden run's fingerprint may
  change.

Run `.\check.cmd` before you finish, and tell me what you built, what you
chose and anything you'd like decided.
