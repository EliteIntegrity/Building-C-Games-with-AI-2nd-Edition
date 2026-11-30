# A Review Brief

For a fresh session that reviews work it had no part in, from one commit
to a whole part's. Made from Wickdown's and Wickstand's review briefs in
Chapter 9 of *Building C++ Games with AI*, with their game details turned
into blanks.

---

You're reviewing [a change] to a game, not writing [it]. Don't change, add
or delete any file except the report below. You may build the game and run
its checks, since the build writes only to [the folder git ignores].

First read `AGENTS.md` and the documents it points to. Then review [the
change in the commit ID (`git show ID`), or the changes from the commit
FIRST to LAST (`git log FIRST..LAST` for the commits, and
`git diff FIRST LAST` for the changes)] against them. Look for these, in
this order:

1. **Bugs:** anything that's wrong now, or will be for some input.
2. **Broken rules:** a dependency the architecture doesn't allow, a change
   to a contract's public part, or a standing order ignored.
3. [**What the game must never lose:** such as a recorded run that replays
   differently on another build.]
4. **Missing checks:** input the code trusts but shouldn't, and tests that
   a change like this should have added.
5. **Trouble later:** duplicated code, a file growing too big, or a name
   that misleads.

For each finding, give the file and line, what's wrong, why it matters, and
the fix you'd suggest, and mark it **must fix**, **should fix** or **could
fix**. Say nothing about style the standing orders don't ask for. If
something in the change is done well and might look odd, say so, so nobody
"fixes" it.

Write the report to `docs/reviews/[name].md`, then stop. Another instance
will read it and make the fixes.

---

- Send it to a fresh session that didn't write, brief or review the work,
  from another maker's model when you can. Keep a note of the model and its
  setting.
- Name the work by its commit ids, never "the latest commit", which moves.
- When it's done, `git status --short` should show the report and nothing
  else.
- Trust a finding the reviewer saw happen more than one it reasoned out,
  and try a cheap one yourself.
- Read its notes for you apart from its findings, such as an estimate the
  part has outgrown. They're for you to schedule, not for the fixer.
