Codex has reviewed Part 5, and its report is `docs/reviews/part5.md`.
Read `AGENTS.md` first, as always, and then the report. Then:

- Fix everything it marks **must fix**.
- Fix what it marks **should fix**, unless you disagree. If you do, say
  why instead.
- Fix what it marks **could fix** too: each is small, and Part 6 builds
  on this.
- Don't change anything the report doesn't mention.

Five findings need my decisions as the owner, and here they are.

- **Finding 3, a practice fight's record.** A fight's record carries the
  data's fingerprint, as a run's does, and is replayed only with the data
  it was made with. A fight's record made before this, with no
  fingerprint, is refused with a plain message, since nothing says what
  data it was made with, as a run from an older version is. Keep a
  fixture from before a data-only change and test the refusal and the
  replay with matching data on both runners. If the record's format
  changes, say whether `RULES_VERSION` goes up, as `docs/BALANCE.md`'s
  "After a Change" says, and make any golden file that changes again in
  a set of its own, which I'll commit apart.
- **Finding 9, a card that cycles.** The bot's ready rule counts what a
  card does to the Light all together: a card that gains 1 Light and
  loses 1 doesn't raise it, so the rule "for the Light" doesn't pick it.
  Test it with the report's small case on copied data. The runner's
  1,000-choice stop stays as the backstop.
- **Finding 11, the runner reading the state.** Use a View or the events
  wherever they give what the runner needs. For anything only the state
  holds, write a narrow exception for the runner's balance reader into
  `docs/ARCHITECTURE.md`, saying what it reads and why, with my OK, and
  add the runner to the check with that exception.
- **Finding 12, the bot's aim.** I gave that OK in my brief for the
  evening's seams, on 28 November: the bot aims a card it plays for the
  Light or a draw at the enemy nearest death, as it aims its other
  attacks. Record it in `docs/DECISIONS.md`.
- **Contract files change only with my OK.** You have it for
  `docs/BOT.md` in finding 9, the shared words header in finding 13,
  the record's contract in finding 3, and any contract test a fix
  needs, with the hash list rewritten. Say which you changed.

Another builder is fanning the hand on the card table, in a worktree of
its own, `<book folder>\pilot-fan`, to be merged after you. Don't
touch that folder. For findings 4 and 8, change the enemies' layout and
their hit tests as the report says, and leave the hand's own code as it
is where you can, so the two meet cleanly.

Before each fix, write a test that fails without it, wherever the tests
can reach. Nothing may change a run: no golden record's hash may change,
except as finding 3 may need. Use no more than 8 processors, since a long
job is running on this computer, play no sound and show no window
(SDL_AUDIO_DRIVER=dummy, SDL_VIDEO_DRIVER=offscreen); the one command's
browser check runs Edge headless and muted, which is fine. Don't run the
long job. Download nothing, write nothing to the Desktop, and change
nothing in `C:\_tools`. Run `.\check.ps1` before you finish, and don't
commit. Tell me what you fixed, what you didn't and why, and anything in
the report you think is wrong.
