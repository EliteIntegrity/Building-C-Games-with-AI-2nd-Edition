You're reviewing a change to a game, not writing one. Don't change, add or
delete any file except the report below.

First read `AGENTS.md` and the documents it points to. Then review the
change in the commit `3bc97c5` (`git show 3bc97c5`) against them. Look for
these, in this order:

1. **Bugs:** anything that's wrong now, or will be for some input.
2. **Broken rules:** a dependency the architecture doesn't allow, a change
   to a contract's public part, or a standing order ignored.
3. **Missing checks:** input the code trusts but shouldn't, and tests that a
   change like this should have added.
4. **Trouble later:** duplicated code, a file growing too big, or a name
   that misleads.

For each finding, give the file and line, what's wrong, why it matters, and
the fix you'd suggest, and mark it **must fix**, **should fix** or **could
fix**. Say nothing about style the standing orders don't ask for. If
something in the change is done well and might look odd, say so, so nobody
"fixes" it.

Write the report to `docs/reviews/3bc97c5.md`, then stop. Another instance
will read it and make the fixes.
