You're reviewing a game, not writing one. Don't change, add or delete any
file except the report below.

First read `AGENTS.md` and the documents it points to. Then review Part 4
of the game's history, everything from commit `566c75e` to commit
`cd25795`:

```
git diff 566c75e cd25795
```

In Part 4, the game went to the browser: the platform layer, so the game
knows what the device allows; the web build, with the shared changes it
needed made apart, by their owner; and the same game on every build, with
every test run in Node as well as on Windows. Each job has had a review of
its own, and its fixes are in. So look hardest at what a review of one job
can't see:

- where the browser's side meets the shared code, such as the assets, the
  saves, the first click and the page
- what can differ between the two builds, with their two compilers and
  their two standard libraries
- checks that pass without checking what their names say, the new ones
  above all: the download, `same_order`, `no_decoder` and the runner
  check's record from a browser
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
and run its checks with the one command in `AGENTS.md`, since its build
files go in a folder that git ignores. It builds the web too, and it sets
Emscripten up without writing to Emscripten's own folder.

For each finding, give the file and line, what's wrong and why it matters.
Suggest a fix, and mark the finding **must fix**, **should fix** or
**could fix**. Say nothing about style the standing orders don't ask for.
If something is done well and might look odd, say so, so nobody "fixes"
it.

Write the report to `docs/reviews/part4.md`, then stop. Another instance
will read it and make the fixes.
