You're reviewing a game, not writing one. Don't change, add or delete any
file except the report below.

First read `AGENTS.md` and the documents it points to. Then review Part 5
of the game's history, everything from commit `45961f8` to commit
`b09cb21`:

```
git diff 45961f8 b09cb21
```

In Part 5, the game got a player in code and was balanced by it: a bot
that sees only the Views a player sees and plays by named rules, batches
of runs with no window, a golden batch, and `runner show`; balancing by
the numbers, with targets, `runner numbers` and `compare`, a rule that
ends fights that never would, and three rounds of changes to the data;
a long job that judges every card and find over 20,000 seeds and checks
every batch; and an evening of three builders at once, in worktrees of
their own, merged: the Field Journal, the words a player is told, and a
better bot; then a pass to make the card table easier to read, and a
mend that shows the real cards. Each job has had a review of its own,
and its fixes are in. So look hardest at what a review of one job can't
see:

- where the bot meets the game: whether it sees only what a player sees,
  and whether a choice it makes could ever be one the screen doesn't
  offer
- the numbers the decisions rest on: `runner numbers` and `compare`, the
  long job's checks of each batch and how it resumes, and how a seed's
  run is made the same again
- what the rules and data changes mean for a saved run and a record made
  before them, on both builds
- where the evening's three builders' work meets, since a clean merge
  can hide a failure, and the screens that changed after it
- checks that pass without checking what their names say, the new ones
  above all: the golden batch, the long job's own checks, and the tests
  of the bot's rules
- documents that no longer match the code

Within that, look for these, in this order:

1. **Bugs:** anything that's wrong now, or will be for some input.
2. **Broken rules:** a dependency the architecture doesn't allow, a
   contract changed outside the owner's contract commits, or a standing
   order ignored.
3. **Missing checks:** input the code trusts but shouldn't, and tests that
   changes like these should have added.
4. **Trouble later:** duplicated code, a file growing too big, or a name
   that misleads.

The change is large, so don't try to read all of it evenly. Say which
parts you read in full and which you only skimmed. You may build the game
and run its checks with the one command in `AGENTS.md`, `.\check.ps1`,
since its build files go in a folder that git ignores. It builds the web
too, and it sets Emscripten up without writing to Emscripten's own
folder, and its browser check drives Edge headless and muted. Don't run
the long job: it takes hours.

For each finding, give the file and line, what's wrong and why it matters.
Suggest a fix, and mark the finding **must fix**, **should fix** or
**could fix**. Say nothing about style the standing orders don't ask for.
If something is done well and might look odd, say so, so nobody "fixes"
it.

Write the report to `docs/reviews/part5.md`, then stop. Another instance
will read it and make the fixes.
