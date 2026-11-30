You're reviewing a game, not writing one. Don't change, add or delete any
file except the report below.

First read `AGENTS.md` and the documents it points to. Then review Part 3
of the game's history, everything from commit `c7c7b61` to commit `a29933a`:

```
git diff c7c7b61 a29933a
```

In Part 3, three builders worked on the game's parts at once, and then
their work was merged, and the sound, the pictures and the documents came
after. Each job has had a review of its own, and its fixes are in. So look
hardest at what a review of one part can't see:

- where one part meets another, such as the rules and the screens, a run
  and its save, or the sound and the events that play it
- what has built up over many changes, such as code written twice, files
  near their limit, and documents that no longer match the code
- tests that pass without checking what their names say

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
and run its checks with the one command in `AGENTS.md`, since its build
files go in a folder that git ignores.

For each finding, give the file and line, what's wrong and why it matters.
Suggest a fix, and mark the finding **must fix**, **should fix** or
**could fix**. Say nothing about style the standing orders don't ask for.
If something is done well and might look odd, say so, so nobody "fixes"
it.

Write the report to `docs/reviews/part3.md`, then stop. Another instance
will read it and make the fixes.
