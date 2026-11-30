You're reviewing a game, not writing one. Don't change, add or delete any
file except the report below.

First read `AGENTS.md` and the documents it points to. Then review Part 6
of the game's history, everything from commit `c694a9f` to commit
`9da5521` on `pilot`:

```
git diff c694a9f 9da5521
```

In Part 6, the game's look was put right. A survey found that the card
table had grown plainer than an earlier build of the game while every
test passed. A first job split the card table's files so the jobs after
it never shared one. The canvas gained tints, glows and rounded boxes,
by a contract. Then builders worked at once: one row of creatures on the
cave floor at their own sizes, each next move in a bubble with an icon
beside its words, the lamp and the Dark, the cave's life, the rest of
the table and the Field Journal's list, followed by a pass over their
seams and framed boxes for a fight's end. Then the game was made ready
to ship, by a contract and two builders at once and a pass over their
seams: a settings screen with the volumes, full screen and the table's
pace; an expedition log of the last 50; a version; saves written off the
game's thread on Windows; a crash log the runner replays; and one
release script that makes a folder for Windows and one for the web, each
with every notice its parts ask for, with Visual C++'s runtime built in
and the Windows release reading its files from beside the program.
A look check at the part's end let the title's painting through its
frame, drew the chosen pace as chosen, and put a phone's Full Screen
in the title's frame.

Last, as a worked example for the book, a lead instance ran one feature
the design leaves out, one-use supplies, through a contract, a builder
and a reviewer of its own, on the branch `supplies`, which never merges
into `pilot`. Its design is under "Supplies" in that branch's
`docs/DESIGN.md`. Review it too, as its own change, from `aa22c95` to
`64c4090`:

```
git diff aa22c95 64c4090
```

Each job has had a review of its own. So look hardest at what a review
of one job can't see:

- saves off the thread: whether the newest save of a file always wins,
  whether closing the game can lose one, and whether Part 4's promises
  still hold, that a failed save loses nothing and the run in play is
  kept for Carry On until a save succeeds
- the crash log: whether it's written safely when the game is already
  failing, whether anything of the player's or the computer's can leak
  into it or onto a screen, and whether the runner's replay of it could
  ever play a different run from the one that crashed
- the release: whether each folder holds every notice for what it
  ships, and whether its check would catch a notice gone missing or a
  folder that only runs beside the project; and whether reading files
  from beside the program, or the runtime built in, could change what a
  Debug build, the tests or the web build do
- whether the table's pace, or anything the look added, could change a
  View, a run or a record, on either build
- where the parallel builders' work meets, since a clean merge can hide
  a failure
- on `supplies`: whether a run that never takes a supply plays and saves
  as on `pilot`, and what it does to a saved run and a record made
  before it
- checks that pass without checking what their names say, the new ones
  above all: the canvas's pixel tests, the release check and the crash
  log's tests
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
parts you read in full and which you only skimmed, and keep the findings
on `supplies` apart from the rest. You may build the game and run its
checks with the one command in `AGENTS.md`, `.\check.ps1`, since its
build files go in a folder that git ignores. It builds the web too, and
it sets Emscripten up without writing to Emscripten's own folder, and its
browser check drives Edge headless and muted. To check `supplies`, read
it with git, and don't check it out in this folder. It's already checked
out in a copy of its own, `C:\LCPPBBG\WITH AI\pilot-supplies`, where you
may run `.\check.ps1` as well, and change nothing else. Don't run the
long job or the release script: the first takes hours, and the second
has been run and checked.

For each finding, give the file and line, what's wrong and why it matters.
Suggest a fix, and mark the finding **must fix**, **should fix** or
**could fix**. Say nothing about style the standing orders don't ask for.
If something is done well and might look odd, say so, so nobody "fixes"
it.

Write the report to `docs/reviews/part6.md`, then stop. Another instance
will read it and make the fixes.
