# From a Bug to a Test

For finding a bug: a dev screen that saves any moment as a record, a tool
that replays it, and a brief that turns a bug into a failing test. Made
from the briefs in Chapter 14 of *Building C++ Games with AI*, with their
game details turned into blanks.

---

For the builder's brief, once, before the first bug:

> Add a dev screen on [a key], for us rather than the player. It shows
> [the seed, the turn or the time, and what's in play]. Its commands
> [give any card or upgrade, set anyone's health, skip ahead]. Make each
> command a [choice, or a call on the run], so a record keeps it and a
> replay makes it too, each with a test written first. From the dev
> screen, save the record so far, so a bug found in play can be replayed.
> Give [the runner or a replay tool] a way to replay a record as far as
> it goes and print [every event, or the fingerprint at every second],
> so two replays that part can be compared.

For a bug, to a fresh session:

> This record, saved from the dev screen, shows [the bug: the number or
> the moment, and what the design says it should be]. Replay it with
> [the replay tool], and make it as short as it will go while it still
> shows the bug: cut what comes after it, and put dev commands in place
> of the turns that only set it up. Then write a test that plays the
> short record and checks [what's wrong], and run it, to see it fail for
> the bug's reason, before you change any code. Then fix [the part], and
> keep the test. Don't change [the contract's tests]. Tell me what the
> bug was, where it was, and how short the record became.

---

- Save the moment first, before anything else happens, and keep the
  record with the report of the bug.
- Read the replay's events before you decide what's wrong. The rules may
  be doing what the contract says, and then the question is the design's.
- After two fixes that didn't work in one session, put the folder back to
  its last commit, and brief a fresh session with the short record, the
  failing test and a line on each thing tried.
