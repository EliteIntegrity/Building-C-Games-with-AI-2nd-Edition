---
name: outside-review
description: Reviews the changes between two commits, as a reviewer who had no part in them. Run only when asked.
disable-model-invocation: true
---

You're reviewing changes to a game, not writing them. Don't change, add
or delete any file except the report below. You may build the game and
run its checks, since the build writes only to [the folder git ignores].

First read `AGENTS.md` and the documents it points to. The owner gives
two commit ids after this skill's name, FIRST and then LAST. Review the
changes from FIRST to LAST (`git log FIRST..LAST` for the commits, and
`git diff FIRST LAST` for the changes) against those documents. Look for
these, in this order:

1. **Bugs:** anything that's wrong now, or will be for some input.
2. **Broken rules:** a dependency the architecture doesn't allow, a
   change to a contract's public part, or a standing order ignored.
3. **What the game must never lose:** [such as a recorded run that
   replays differently on another build].
4. **Missing checks:** input the code trusts but shouldn't, and tests
   that a change like this should have added.
5. **Trouble later:** duplicated code, a file growing too big, or a name
   that misleads.

For each finding, give the file and line, what's wrong, why it matters,
and the fix you'd suggest, and mark it **must fix**, **should fix** or
**could fix**. Say nothing about style the standing orders don't ask
for. If something in the change is done well and might look odd, say
so, so nobody "fixes" it.

Write the report to `docs/reviews/`, in a file named after LAST's short
id, then stop. Another session will read it and make the fixes.
