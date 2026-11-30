# Merge Day

For bringing several builders' branches back into one game: a rehearsal in
a throwaway copy, the merge, and a brief for the work the merge leaves.
Made from Wickdown's and Wickstand's merges and merge-day briefs in
Chapter 19 of *Building C++ Games with AI*, with their game details turned
into blanks.

---

The rehearsal, from the game's folder, on `main`, then the same merges in
the game's folder with each branch's own name, for the same tree id:

    git clone . ..\[game]-rehearsal
    cd ..\[game]-rehearsal
    git merge --no-edit origin/[each branch, in the order it was built]
    [the one command]
    git log -1 --format=%T

Then, in each working copy a merge-day builder will use, `git merge main`.

For a builder where the branches meet:

> [The branches] are merged, so [the game is whole]. [N] builders now work
> at once, each in a working copy of its own. You're working where the
> halves meet, and [the other builder] is [writing data]. Yours is
> [everything outside its files except the contracts]. Anything for
> `AGENTS.md` or `docs/` goes in your report. The builders' reports and
> my reviews are in [their folders]: read them first.
>
> - [A test that fails only after the merge]: find out why before you
>   change anything. A contract test changes only with my OK.
> - [Each thing a builder left for the merge, a line each: a patch it
>   couldn't apply, a file two builders each made, a name one writes and
>   the other puts in a sentence.]
> - Then play the merged game unseen, and look for anything else that
>   doesn't fit. Fix what's small, and list the rest.
>
> [Nothing you do may change a golden record.] Run [the one command]
> before you finish, and tell me what you built, what you chose and
> anything you'd like decided.

---

- Merge one branch at a time, and run the one command in the rehearsal,
  before the real merge.
- A test that fails only after a merge belongs to neither builder. It's
  yours, and its fix goes to whoever owns the test, with both halves.
- Read every report's notes for the merge into one list, and split it
  again by owner, so no two merge-day builders share a file.
- When two builders' work fits only together, rehearse their merge too.
- Search for `<<<<<<<` before committing a merge that stopped.
