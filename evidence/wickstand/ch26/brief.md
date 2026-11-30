Wickstand needs a player in code: a bot that plays whole runs with no
window, faster than real time, so that its balance can be measured in the
next job, and crashes and runs that never end turn up by seed.

- **What the bot sees** is only what a player sees on the screen: where
  the caver is, the creatures near it, the sparks, the lamp, and the
  cards when an upgrade is offered. It never reads the rules' state
  behind them. Say what it reads, and make a check hold it to that.
- **What the bot does.** Each step it gives the flow the same commands a
  player's keys would, steering away from what would hurt and towards
  sparks, and when cards are offered it takes one by plain rules. Its
  rules are few and named, each with a test, so a reader can change one
  and see what it does. The same screen gives the same commands: no clock
  and no chance of its own, so a bot's run is a record like any other and
  replays to the same fingerprint. It plays better than steering by
  chance, and better than standing still.
- **It can lean,** for the next job: take a named upgrade whenever it's
  offered, or never take it.
- **Batches.** A tool plays a number of runs from a first seed, each to
  its end, on the fixed step with no window and no sound, on Windows and
  in Node. It writes a summary, a line for each run (how long it
  lasted, how it ended, what hurt it most, what it took) and each run's
  record. A run still going past its ten minutes, or a crash, is named by
  its seed, and the batch goes on.
- **How fast.** Measure how many ten-minute runs a minute plays on this
  computer, so the book can say how long a thousand take.

Before each change, write a test that fails without it. Nothing may
change a run: no golden fingerprint may change. Keep `check.cmd` passing
on all four presets, and tell me what you built, what the bot's rules
are, what a first batch of a hundred runs said, and anything you'd like
decided.
