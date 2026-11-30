# Wickdown: The Long Job

The long job plays every batch `docs/BALANCE.md` judges the game by, each over 20,000 seeds, ten times the judging seeds, to settle what Chapter 27's rounds were too short to. It runs on this computer with nobody watching, and is inspected when it comes back. It's `tools/longjob.ps1`, with its checks in `tools/longjob-checks.ps1` and its table in `tools/longjob-results.ps1`, which it reads in, and it changes nothing in the game, its rules or its data.

## What It Runs

From the project folder, once `.\check.ps1` has built the Release runner:

```powershell
powershell -ExecutionPolicy Bypass -File tools\longjob.ps1
```

It plays 166 batches, each `runner batch 20000 1`, and counts each with `runner numbers`, with the data it was played with:

- **base:** the game's data, with no leanings.
- **never-<card> and take-<card>:** for each of the 70 cards of the `common`, `uncommon` or `rare` rarity, in the catalog's order, with `--never` and with `--take`.
- **find-<find>:** for each of the 25 finds, on a copy of the data whose `tuning.json` gives that find alone as its `startingFinds`.

Then it judges each card with `runner compare` on its never and take batches, and each find on the base batch and its own, as "Judging One Card or One Find" says.

Its options: -Out, the folder it writes into; -Seeds, for a trial with fewer; -Workers, how many batches play at once; -Runner, a runner to copy at the first start in place of the Release build's, as its tests copy theirs; -Only, followed by names of batches, such as `-Only base,never-crowbar,take-crowbar`, to play and check those alone; and -Check, to check the batches the folder holds and print the table, playing, stopping and moving nothing. An option it doesn't know stops it before it starts.

## What It Writes

Everything goes into C:\Temp\wickdown-longjob, outside the repository, or the folder its -Out option names, made whole from the folder it's started in when it's relative:

- **job:** the job's own copy of the runner and of `data/`, a copy of the data for each find, job.txt, saying the seeds, the commit and the runner's hash, and manifest.txt, which pins the hash of every file in the job folder and the fingerprint of each copy of the data, as the job's runner gives it in the record of one run played with it. It's made at the first start, whole or not at all, so every batch is played by the same runner and data, even if the project is built again meanwhile.
- **batches, a folder for each batch:** what `runner batch` writes, `numbers.txt`, the runner's console in play.log and count.log, and done.txt once it's finished. A batch that failed keeps its folder, ending .failed, until the job is run again, with problems.txt, saying why, if it failed its checks.
- **quarantine:** a folder of a batch's own name that wasn't the batch, whole, when the job was run again, set aside with quarantined.txt, saying why, and kept for whoever looks, since it's never counted.
- **judgments:** what `runner compare` said of each card and find.
- **progress.txt:** a line as each batch ends, the same as the console shows, such as `37 of 166 done: take-heavy_hammer, won 4321 of 20000, in 95 s`, and one for each folder set aside, so anyone can see how far it's got.
- **results.txt:** what the checks found, and the table.

## How It Survives a Stop

A batch plays into a folder whose name ends .playing. Only once its batch and its numbers have both ended well, and its folder holds the batch its name says, whole, as the first two checks below say, does it get done.txt and lose the .playing, in one rename, and otherwise it ends .failed. Run again, by the same command, the job first stops every runner of its own copy still going, and the consoles that started them, and waits until each has exited. Then it refuses to go on, playing nothing, if its copy isn't as it was made: job.txt of other seeds, or with another runner's hash, a file that isn't as manifest.txt pinned it, or isn't in it, or a find's copy of the data that isn't the data with that find alone to start with. A job made before the manifest can't go on, and is started again into a new folder. Otherwise it deletes every folder ending .playing or .failed, checks every folder of a batch's own name, sets aside in quarantine each that isn't the batch, whole, with done.txt, and plays those batches again whole, from the first not finished. So a batch half-written when the computer restarted, or the job was stopped, or a folder under another batch's name, is never counted. A lock file keeps a second job from playing into the same folder at once.

## How It Shares the Computer

It plays as many batches at once as all but two of the processors Windows counts, 18 of this computer's 20, each a runner of its own, which plays on one processor. It runs at Windows' lowest priority, Low in Task Manager, which every runner it starts inherits. The runners have no window, their console going into the logs, and SDL's video driver is offscreen and its audio driver dummy, so nothing shows or sounds.

## What's Checked When It Comes Back

Before any number is believed, the job checks every batch, at its end, or whenever it's run again once every batch is played, or with -Check. A problem names its batch, so a batch that isn't there, or isn't whole, is a problem of its own, and the rest are still checked:

- **Every batch finished, whole:** each has its folder, with done.txt, `summary.txt`, `runs.txt`, as many runs' records as seeds, no `playing.txt`, and `numbers.txt`, which starts with the summary's lines, and counts the card a card's batch leans on; and `runs.txt` holds seeds 1 to 20,000, in order, each once, whose ends are the summary's won, lost, stuck and endless.
- **Every batch is the one its name says:** its summary is of 20,000 runs from seed 1, with exactly its own leanings, `take <card>` or `never <card>`, and no others; and its `numbers.txt` has the fingerprint manifest.txt pinned for its data, the game's data's for the base batch and each card's, and its own find's copy's for each find.
- **No run stuck, endless or crashed:** every run in `runs.txt` won or lost, the summary's stuck and endless are 0, and no `playing.txt` is left, which a crash leaves. A batch with a stopped run judges nothing, so its verdict is void, and its seeds are named.
- **The counts add up, each counted again from the runs:** in `numbers.txt`, each `lost on` line is `runs.txt`'s lost runs on that level; its silver started, earned and spent add up to the silver it ended with; a never batch took its card no times; a find batch's every run held its find, by its `find` line's runs; and its `target wins`, `target losses` and `target decks` are as "The Targets" in `docs/BALANCE.md` gives them, counted again from its runs and its card lines, with the starting deck's cards from its `tuning.json`, and all three `no` in a batch with a stopped run, which meets no target.
- **Each judgment, counted again seed by seed:** each `runner compare` is of 20,000 seeds, with each batch's won, the seeds only each won, as the two batches' `runs.txt` give them, and the verdict those give, by the test in "Judging One Card or One Find". A judgment the job can't check is `failed`, one of a batch that isn't there `missing`, and one of a pair with a stopped run `void`.
- **The totals for each target:** the base batch's wins, and the losses on levels 9 to 13, by its runs, with its `target wins`, `target losses` and `target decks`; the cards judged `worse` when taken, and of them those the bot ends turns holding, as "The Bot Before the Game" says; how many cards aren't judged, `void`, `too few`, `failed` or `missing`, or left out by -Only; and so whether no card is better left untaken: no, if one the bot plays is judged worse, or else yes only once every card is judged, and otherwise not settled. The same for the finds: how many are judged better, the same or worse to start with, and how many aren't judged.

Last it prints one table, and writes it into results.txt: a line for each card and each find, with the first batch's wins, the never batch's or the base batch's, the second's, the take batch's or the find's, the seeds only each won, as `runner compare` gave them, the verdict, and a note where the bot, not the card, is judged: a card it never drew, or one it passed at least as often as it played. It exits with 0 when no check found a problem, and with 1 otherwise.

## How Long It Takes

Measured on 27 November 2026, on this computer, with 18 batches at once: over 2,000 seeds a batch, the job played and counted all 166 batches in 5.1 minutes, a batch of 2,000 runs and its numbers in about half a minute, and checked them in 3 seconds, writing 1.4 GB. The time grows with the seeds, so the real job, over 20,000, takes about 55 minutes, and writes about 14 GB, most of it the 3.3 million runs' records, which `runner numbers` needs, and which are kept, so any number can be counted again. On 28 November 2026, the checks of one batch of 20,000 runs, made up for the measuring, took about a third of a second, so the checks of every batch take about a minute at the end, and about a minute more when the job is run again with batches finished.

## Trying It First

With fewer seeds, into a folder of its own in the system's temporary folder, the job plays and checks the same batches, as the trials before the first real run did, or with -Only, the batches it names:

```powershell
powershell -ExecutionPolicy Bypass -File tools\longjob.ps1 -Seeds 200 `
    -Out $env:TEMP\wickdown-trial\job200
```

Under 1,000 seeds, every verdict is `too few`, as `runner compare` gives it, so no card's or find's target is settled.

## Its Tests

The job's own tests, `tests/LongJobTests.ps1`, run by CTest in the Windows presets with that build's runner, play seven of its batches over three seeds, with -Only, into a folder of their own in the build folder, and plant what Part 5's review found it let past, each of which it must catch and name: two cards' take batches exchanged, two finds' batches exchanged, a batch's done.txt gone, a batch that isn't there, the base batch among them, a changed runner or find's data, a runner left going by a stopped job, with a relative -Out, which it must stop and wait for, leaving a runner of another folder going, a loss moved between levels, a target turned, a never batch that took its card, and a comparison whose two counts of seeds only one batch won were both raised. A trial too short to judge anything must settle no target.
