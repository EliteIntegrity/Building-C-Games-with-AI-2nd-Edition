Wickstand goes to the browser over the next three chapters. The web build
itself is the next one's. This job is what the browser changes, behind
the app part, with Windows playing exactly as it does now.

- **One struct says what the device allows,** filled in only in
  `src/app`, so the flow and the look never ask which computer they're
  on, and the tests can try both. `kCanQuit` is the first of it.
- **Sound waits for the first key or button.** Browsers allow no sound
  before a press. Where that holds, the title says so in the game's own
  words, nothing is heard, and the first press starts the sound and does
  nothing more.
- **The save lives in the browser's storage there.** SDL's folder for the
  user's files is only in memory in a browser, so the save must be made to
  last, and read back as the game starts. The records the dev screen
  writes beside the program have nowhere to go in a browser, so there it
  doesn't write them, and says so on the dev screen.
- **The window can be any size,** and the cave scales to fit it with bars,
  as the size changes, on Windows too.
- **A hidden page stops time.** When a browser tab is hidden, it stops
  sending frames, so a run must pause, as a lost window does now, and not
  catch up a minute of steps when it comes back. Say how the fixed step
  meets that.
- Wickstand is played with a keyboard or a gamepad. Touch is out of
  scope, so say so in the documents.
- Nothing you do may change a run, so no golden run's fingerprint may
  change.

Before each change, write a test that fails without it, wherever the
tests can reach. The browser's side can only be tried once it builds, in
the next chapter, so write it, guarded for Emscripten, and say what's
untried. Keep `check.cmd` passing, bring the documents up to date, and
tell me what you built, what you chose, and what the web build should
know.
