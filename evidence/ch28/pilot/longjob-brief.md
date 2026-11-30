Plan a long job and make it ready to run: a batch of work big enough to take a couple of hours, which runs on this computer tonight with nobody watching, and is inspected when it comes back. It's both games' balance on their new numbers, the judgments Chapter 27's rounds were too short to settle.

What it runs:

- **Wickdown,** in `C:\LCPPBBG\WITH AI\pilot`, as `docs/BALANCE.md` says: the base batch, every card judged by its take and never batches, and every find by runs that start with it, each over 20,000 seeds, with `runner numbers` and `runner compare` for each.
- **Wickstand,** in `C:\LCPPBBG\WITH AI\wickstand`, as its `docs/DESIGN.md` and decision 33 say: the person-like bot's base batch, with random cards and with its own, and every upgrade judged by its take and never batches, each over 1,000 seeds.

What the plan must settle, written as `docs/LONGJOB.md` in each game, short:

- **What it runs and what it writes,** each batch to a folder of its own, outside the repository, and a progress line as each batch ends, so anyone can see how far it's got.
- **How it survives a stop.** If the computer restarts or the job is stopped, running it again carries on from the first batch not finished, and never counts a half-written batch.
- **How it shares the computer.** It uses all but two of the cores, at low priority, with no window and no sound.
- **What's checked when it comes back,** before any number is believed: every batch finished, no run stuck, endless or crashed, the counts add up, and the totals for each target. And what it prints at the end: one table for each game.

Write each game's job as a script in its `tools` folder, run by one command, and try it with a small number of seeds first, so the real run won't fail an hour in. Estimate the real run's time from that. Don't start the real run: I'll start it myself, so I can keep the computer awake while it runs.

Nothing in either game's code, rules or data changes. Keep each one command passing, don't commit, and tell me the command for each job, your estimate of its time, and anything you'd like decided.
