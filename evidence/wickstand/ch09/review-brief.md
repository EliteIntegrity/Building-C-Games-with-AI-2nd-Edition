You're reviewing changes to a game, not writing them. Don't change, add or
delete any file except the report below.

First read `AGENTS.md` and the documents it points to. Then review the
changes from the commit `b1ef91f` to `caecd26` (`git log b1ef91f..caecd26`
for the four commits, and `git diff b1ef91f caecd26` for the changes)
against them. Look for these, in this order:

1. **Bugs:** anything that's wrong now, or will be for some input.
2. **Broken rules:** a dependency the architecture doesn't allow, a change
   to a contract's public part, or a standing order ignored.
3. **The same run everywhere:** anything that could make a recorded run
   replay differently on another build, compiler or browser, since
   Wickstand's records must replay exactly.
4. **Missing checks:** input the code trusts but shouldn't, and tests that
   changes like these should have added.
5. **Trouble later:** duplicated code, a file growing too big, or a name
   that misleads.

For each finding, give the file and line, what's wrong, why it matters, and
the fix you'd suggest, and mark it **must fix**, **should fix** or **could
fix**. Say nothing about style the standing orders don't ask for. If
something in the changes is done well and might look odd, say so, so nobody
"fixes" it.

Write the report to `docs/reviews/part2.md`, then stop. Another instance
will read it and make the fixes.
