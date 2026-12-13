# A Job Nobody Watches

For work that runs for hours while nobody watches, such as thousands of
batches of a game's runs: a brief that plans the job before it runs, and
a brief for a fresh session to inspect it before anyone believes a
number. Made from Wickdown's and Wickstand's briefs in Chapter 28 of
*Building C++ Games with AI*, with their game details turned into blanks.

---

For the job's plan, before anything runs:

> Plan a long job and make it ready to run: [the work], big enough to
> take [hours], which runs on this computer [tonight] with nobody
> watching. Nothing in the game changes. Write the plan as
> [docs/LONGJOB.md], short:
>
> - **What it runs and what it writes,** each [batch] to a folder of its
>   own, outside the repository, and a progress line as each one ends.
> - **How it survives a stop.** Run again, it carries on from the first
>   [batch] not finished, and never counts a half-written one.
> - **How it shares the computer.** All but [two] of the processors
>   Windows counts, at low priority, with no window and no sound.
> - **What's checked when it comes back,** before any number is
>   believed: every [batch] finished and each the [batch] its name says,
>   played by the [runner and data] the job began with; no run stuck or
>   crashed, the counts add up, and [the totals for each target].
>
> Write it as a script run by one command, try it with [a tenth of the
> work] first, and estimate from that the real run's time and the room
> it will take on the disk. Don't start
> the real run: I'll start it, so I can keep the computer awake.

For a fresh session, once the job comes back:

> A long job ran with nobody watching, and came back. Inspect it before
> anyone believes a number from it. [Where its folders are.] Check what
> the job says it checked, yourself, from the files. Recount [a few
> batches] with the project's own tools, and replay a few records. Then
> read the results against [the targets], and say which [verdicts] judge
> [the bot] rather than [the game]. Change nothing, and say plainly if a
> number shouldn't be believed.

---

- Stop the trial on purpose, hard, and check that a second start throws
  away what was half-written.
- Keep what the job writes outside the repository and any folder the
  computer may empty, so any number can be counted again.
- A verdict just over its line isn't settled until both halves of the
  seeds say it.
- For several builders at once, `kit/splitting-the-work.md` and
  `kit/merge-day.md`, with whatever two of them would each write in one
  part both may use.
