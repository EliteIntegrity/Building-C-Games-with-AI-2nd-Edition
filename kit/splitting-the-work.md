# Splitting the Work

For a job big enough for several builders at once: the owners table for
the standing orders, the working copies, and the opening of each
builder's brief. Made from Wickdown's and Wickstand's briefs and standing
orders in Chapter 15 of *Building C++ Games with AI*, with their game
details turned into blanks. Freeze what the builders share first, with a
contract brief from `kit/contract-brief.md` that says why: "[Two of them]
[use it], so before they start they need it, frozen, or each would write
its own."

---

For the standing orders, once what they share is committed:

> ## Who Owns What, in [this stage]
>
> From [now] until [the merge], [N] builders work at once: [the X builder
> and the Y builder]. Each has a working copy of its own, a git worktree
> on a branch of its own, and changes only what this table says it owns.
> If a job needs a change to anything else, stop and tell me what, and
> why, before you make it.
>
> | What | Who owns it |
> |---|---|
> | [its folders, files and tests] | The [X] builder |
> | [its folders, files and tests] | The [Y] builder |
> | Everything else: [what they share], this file and `docs/` | Me, frozen |
>
> - [Where two builders' work meets: who keeps which public part as it
>   is.]
> - Put anything you'd add to this file or to `docs/` in your report
>   instead, and I'll add it when the work is merged.

Then a working copy for each builder, from the game's folder:

    git worktree add -b [branch] ..\[game]-[branch]

Each builder's brief starts:

> From this job, [N] builders work at once, each in a working copy of its
> own, and `AGENTS.md` says what you own. You're building [X], in [its
> folder], on the branch [branch]. Work only in that folder.

---

- Give each builder files of its own, down to its own list of files.
- Freeze with checks: the contract's list for each shared header, and a
  check for each rule of the form "only this part does that".
- Read every brief for something two of them name that nobody has made.
- Start each review with `git status --short`, held against the table.
