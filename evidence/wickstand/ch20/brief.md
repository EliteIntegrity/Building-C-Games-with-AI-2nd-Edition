From this job, three builders work on Wickstand at once, each in a working
copy of its own, and `AGENTS.md` says what you own. You're building its
sound: every sound the sound's frozen front, `src/sound/sound.h`, names,
made in code from waves and noise. Its throwaway prototype made its sounds
from recipes, on the branch `prototype`, which you may read with git.

- Write a recipe for each named sound, to the design's table, with the
  cave's echo, some sounds more than others.
- Hot Wick hurts a creature every step, so its sizzle needs thinning out.
- Mix everything so that a busy minute never clips, and keep the mixing
  quick enough for the Debug and AddressSanitizer builds.
- Add a sounds tool in `tools`, with my OK to add its target to
  `CMakeLists.txt`, that writes each sound alone to a WAV file, so that
  someone can listen to them one by one without playing.
- Nothing you do may change a run, so no golden run's fingerprint may
  change.

Run `.\check.cmd` before you finish, and tell me what you built, what you
chose, where the WAV files are and anything you'd like decided.
