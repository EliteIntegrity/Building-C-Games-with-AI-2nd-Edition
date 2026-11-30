# Wickstand: The Long Job

The long job plays the bot's batches that the balance runs judge the game by, each over 1,000 seeds, twice the 500 of the first balance runs, to settle what they were too short to. It runs on this computer with nobody watching, and is inspected when it comes back. It's `tools/longjob.cmd`, which runs `tools/longjob.ps1`, whose checks are in `tools/longjob-checks.ps1` beside it, and it changes nothing in the game, its rules or its tuning.

## What It Runs

From this folder, once `check.cmd` has built `windows-release`:

```powershell
tools\longjob.cmd
```

It plays 26 batches, each of seeds 1 to 1,000, with the batch tool, by the bot of decision 32, which acts a tenth of a second late on the swarm and a quarter of a second late on a bat's tell:

- **base-random:** the cards taken at random, `--cards random`, for the design's aim of 4 to 6 wins in 10.
- **base-rules:** the cards taken by the bot's own rules.
- **take-\<upgrade\> and never-\<upgrade\>:** for each of the 12 upgrades, `--take` or `--shun`, with the cards otherwise at random, as decision 33 judged them, for the aim that taking one whenever it's offered wins 3 to 8 runs in 10.

Each batch is played in ten parts of 100 seeds, each a batch tool of its own with its own `--first` and `--out`, as `AGENTS.md` says to play more at once, so that the parts keep the processors busy to the end, and a stop loses at most a part.

-Seeds and -Part must be 1 or more, and -Workers 0, which means all but two of the processors, or more. The job refuses any other value before it makes or deletes anything.

## What It Writes

Everything goes into C:\Temp\wickstand-longjob, outside the repository, or the folder its -Out option names:

- **job:** the job's own copy of the Release `batch.exe`, made at the first start, so every part is played by the same tool even if the game is built again meanwhile, and job.txt. Its lines are read by their first words: `seeds 1000 part 100`, `tool` and the copy's SHA-256 hash, `version` and the game's version, `made` and when, and `upgrades` and the upgrades' names. The version and the names are the copy's own, as `batch.exe --about` prints them, and the hash is the copy's, so job.txt says nothing that the checkout says and the copy might not. An older job's job.txt, such as that of the job that ran on 28 November, has a `commit` line and no `version` line, and still reads.
- **batches, a folder for each batch,** and in it one for each part, such as seeds-101-200: part.txt, which binds the part to the job (see the next section), what the batch tool writes, its `summary.txt` and `records`, and its console in console.txt.
- **progress.txt:** a line as each batch ends, the same as the console shows, such as "7 of 26 done: take-quick_hands, won 512 of 1000", and for any part that fails, a line saying so and a line for each problem its checks found, so anyone can see how far it's got.
- **results.txt:** what the checks found, and when they found nothing wrong, the aims, the verdicts and the table.

## How a Part Is Bound

As a part starts, before the batch tool does, the job writes part.txt into its folder, naming the job's tool by its hash and the exact words the tool is given, but for `--out`, since the folder is renamed once the part is finished:

```
tool 1963bc8b257ec7d3904724ca597827952bc03b8821155768f360565c4d256365
words --runs 100 --first 101 --take quick_hands --cards random
```

A finished part counts only when its part.txt names the hash in job.txt's `tool` line and the part's own words, which the job works out again from the batch and the part's seeds. So a part played by another tool, or with other words, or copied in from another job, is found, even when the game's version is the same, as it is for two builds whose bots differ.

## How It Survives a Stop

A part plays into a folder whose name ends .playing. Only once the batch tool has exited with 0, or with 2 for a run still going or crashed, and the part has passed every check of a part below, does it lose the .playing, in one rename, so a folder of a part's own name is always a finished part, and a batch is finished once all ten are. A part that fails, by its exit or its checks, becomes .failed instead, and progress.txt says why.

Run again, by the same command, the job stops any batch tool of its own copy still going, and then, before it plays anything:

- **It refuses a folder of another job:** one whose job.txt names other seeds or another part's size than the job was given.
- **It refuses a changed copy:** it hashes `job\batch.exe` and refuses if the hash isn't job.txt's `tool` line, so no part can be played by another tool than the finished ones were.
- **It checks every part already finished,** by every check of a part below, and if any fails, it says which part and why, one line for each problem, and stops, deleting and changing nothing more, so that someone can look at the part before it's ever played again or counted.

Only then does it delete every part's folder ending .playing or .failed, and play those parts again whole, from the first not finished, skipping every one that is. So a part half-written when the computer restarted, or the job was stopped, is never counted. Each refusal exits with 1. A lock file keeps a second job from playing into the same folder at once.

## How It Shares the Computer

It plays as many parts at once as all but two of the processors Windows counts, 18 of this computer's 20, each a batch tool of its own, which plays on one processor. It runs at Windows' lowest priority, Low in Task Manager, which every tool it starts inherits. The tools have no window, their console going into console.txt, and SDL's video driver is offscreen and its audio driver dummy, so nothing shows or sounds.

## What's Checked

Before any number is believed, each part is read and checked on its own, and only then are its runs merged into its batch's. Every part is checked as it finishes, every finished part when the job is run again, and every part of every batch once all are played. A part is whole only with:

- **Its binding:** a part.txt naming the job's tool hash and the part's own words, as the section above says.
- **One first line:** exactly one, naming its own number of runs and first seed, the bot, its batch's lean, such as "never taking quick_hands, taking cards at random", and the job's version.
- **One closing line:** exactly one, naming its own number of runs, whose won, fell, still going and crashed are the counts of its own rows, so that counts wrong in two parts can't cancel out across the batch.
- **One row for each of its seeds:** exactly one for each seed of its own part, and none for another, so that rows swapped between two parts are found though the batch's seeds stay whole. A row is read with its exact clock in steps, as in `seed 42: fell at 6:12 (44690 steps), level 9, ...`, or without them, as in the summaries of the job that ran on 28 November, and where it has them, its time must be theirs.
- **Its records:** for every run that won or fell, `records\seed-N.txt`, beginning with the lines `wickstand record`, `version` and the job's version, and `seed N` for its own seed; and no file ending .writing, which the batch tool leaves only when a record wasn't written whole, since it writes each under that name, checks it and only then renames it.

Then, for the whole job:

- **Its tool:** `job\batch.exe`'s hash is job.txt's `tool` line.
- **Every batch finished:** all ten of its parts, each whole, and together seeds 1 to 1,000, each once.
- **No run still going or crashed:** every run's line says it won or fell. A run still going a minute past its time is the batch tool's endless run, and one that threw or faulted its crash, and each is named by its seed.
- **One version:** for a job whose job.txt has no version, every part's first line names the same one.

When the checks find any problem, the job prints them, and writes them into results.txt, and gives no aims, no verdicts and no table, since a number from a batch with a part missing or wrong would count a missing seed as a loss. Each problem names its batch and part, such as `base-random seeds-101-200: no part.txt binds it to the job's tool`, or its batch alone, or the job.

When they find none, it gives the totals for each target: base-random's wins, against the aim of 4 to 6 in 10; each take batch's wins, against 3 to 8 in 10, and the upgrades outside it; and each upgrade's take batch judged against its never batch, seed by seed, as Wickdown's `runner compare` judges two batches: of the seeds only one of the two won, the take batch is better or worse when the difference squared is at least four times their number, two standard deviations, and otherwise the same.

The aims it doesn't measure are standing still, which fell within 3 minutes in 463 runs of 500 in decision 33, and the bats' share, which is measured from John's own runs.

Last it prints one table, and writes it into results.txt: a line for each batch, with its wins, its falls, when its falls came on average, the level its runs reached on average, and for a take batch, the seeds only it won and only its never batch won, the verdict, and the aim. When its falls came is worked out as the batch tool works out its own: the falls' steps added up and divided by their number, dropping what's left, then into whole seconds, then minutes and seconds. For a batch whose rows have no steps, it's from their whole seconds instead, which can be a second early, and the table marks it with a star and says so beneath.

## Checking Alone

To check a job's folder without playing anything, as when it has come back, or while it's still playing:

```powershell
tools\longjob.cmd -Check -Out C:\Temp\wickstand-longjob
```

It takes the seeds and the part's size from the folder's job.txt, so it's given -Out alone. It hashes the frozen copy against job.txt, checks every part of every batch as the section above says, and prints what the checks found, and the table when they found nothing wrong. It writes nothing, no lock file, progress.txt or results.txt, deletes nothing, stops no process and runs no program, and exits with 0 when every check passed and 1 otherwise, or when the folder holds no job.

Given `-Expect <file>` as well, it exits with 0 only when the problems it finds are exactly the lines of that file. CTest runs it so, as it runs the other checks, on two small jobs in `tests/longjob`, each of two seeds a batch in parts of one, with one upgrade, so four batches, and a short text file standing in for the frozen tool: `good`, which must pass, and `faults`, whose planted faults must be exactly those in `tests/longjob/expected.txt`; and on `docs`, which holds no job, where it must fail.

On the job that ran on 28 November, 26,000 runs, the check took about 7 minutes the first time, reading every part's records from the disk, and 25 seconds again once Windows held them.

## How Long It Takes

Measured on 27 November 2026, on this computer, with 18 parts at once: over 20 seeds a batch, in parts of 10, the job played all 26 batches, 520 runs, in 2.3 minutes, each batch tool playing about 11 ten-minute runs a minute, against about 27 for one playing alone, and checked them in under a second, writing 20 MB. The time grows with the seeds, so the real job, 26,000 runs, takes about two hours, and writes about 1 GB, most of it the runs' records.

## Trying It First

With fewer seeds, into a folder of its own in the system's temporary folder, the job plays and checks the same batches:

```powershell
tools\longjob.cmd -Seeds 20 -Part 10 -Out $env:TEMP\wickstand-trial\job20
```

Under 1,000 seeds, every verdict is "too few".
