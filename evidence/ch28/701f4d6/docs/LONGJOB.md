# Wickdown: The Long Job

The long job plays every batch `docs/BALANCE.md` judges the game by, each over 20,000 seeds, ten times the judging seeds, to settle what Chapter 27's rounds were too short to. It runs on this computer with nobody watching, and is inspected when it comes back. It's `tools/longjob.ps1`, and it changes nothing in the game, its rules or its data.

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

## What It Writes

Everything goes into C:\Temp\wickdown-longjob, outside the repository, or the folder its -Out option names:

- **job:** the job's own copy of the Release runner and of `data/`, a copy of the data for each find, and job.txt, saying the seeds, the commit and the runner's hash. It's made at the first start, whole or not at all, so every batch is played by the same runner and data, even if the project is built again meanwhile.
- **batches, a folder for each batch:** what `runner batch` writes, `numbers.txt`, the runner's console in play.log and count.log, and done.txt once it's finished.
- **judgments:** what `runner compare` said of each card and find.
- **progress.txt:** a line as each batch ends, the same as the console shows, such as `37 of 166 done: take-heavy_hammer, won 4321 of 20000, in 95 s`, so anyone can see how far it's got.
- **results.txt:** what the checks found, and the table.

## How It Survives a Stop

A batch plays into a folder whose name ends .playing. Only once its batch and its numbers have both ended well does it get done.txt and lose the .playing, in one rename, so a folder of a batch's own name is always a finished batch. Run again, by the same command, the job stops any runner of its own copy still going, deletes every folder ending .playing or .failed, and plays those batches again whole, from the first not finished, skipping every one that is. So a batch half-written when the computer restarted, or the job was stopped, is never counted. A lock file keeps a second job from playing into the same folder at once, and a job started with other seeds than the folder's refuses.

## How It Shares the Computer

It plays as many batches at once as all but two of the processors Windows counts, 18 of this computer's 20, each a runner of its own, which plays on one processor. It runs at Windows' lowest priority, Low in Task Manager, which every runner it starts inherits. The runners have no window, their console going into the logs, and SDL's video driver is offscreen and its audio driver dummy, so nothing shows or sounds.

## What's Checked When It Comes Back

Before any number is believed, the job checks every batch, at its end, or whenever it's run again once every batch is played:

- **Every batch finished:** each has its folder, with done.txt.
- **No run stuck, endless or crashed:** every run in `runs.txt` won or lost, the summary's stuck and endless are 0, and no `playing.txt` is left, which a crash leaves. A batch with a stopped run judges nothing, so its verdict is void, and its seeds are named.
- **The counts add up:** `runs.txt` holds seeds 1 to 20,000, in order, each once; its ends are the summary's won, lost, stuck and endless, which add up to its runs; `numbers.txt` starts with the summary's lines, its `lost on` lines add up to the lost, and its silver started, earned and spent add up to the silver it ended with; every card's batches have the base batch's data fingerprint, and every find's batch one of its own; and each `runner compare` is of 20,000 seeds, with each batch's won, and only first less only second is the first's won less the second's.
- **The totals for each target:** the base batch's wins, and the losses on levels 9 to 13, with its `target wins`, `target losses` and `target decks`; the cards judged `worse` when taken, and of them those the bot ends turns holding, as "The Bot Before the Game" says, so whether no card is better left untaken; and how many finds are judged better, the same or worse to start with.

Last it prints one table, and writes it into results.txt: a line for each card and each find, with the first batch's wins, the never batch's or the base batch's, the second's, the take batch's or the find's, the seeds only each won, the verdict, and a note where the bot, not the card, is judged: a card it never drew, or one it passed at least as often as it played.

## How Long It Takes

Measured on 27 November 2026, on this computer, with 18 batches at once: over 2,000 seeds a batch, the job played and counted all 166 batches in 5.1 minutes, a batch of 2,000 runs and its numbers in about half a minute, and checked them in 3 seconds, writing 1.4 GB. The time grows with the seeds, so the real job, over 20,000, takes about 55 minutes, and writes about 14 GB, most of it the 3.3 million runs' records, which `runner numbers` needs, and which are kept, so any number can be counted again.

## Trying It First

With fewer seeds, into a folder of its own in the system's temporary folder, the job plays and checks the same batches, as the trials before the first real run did:

```powershell
powershell -ExecutionPolicy Bypass -File tools\longjob.ps1 -Seeds 200 `
    -Out $env:TEMP\wickdown-trial\job200
```

Under 1,000 seeds, every verdict is `too few`, as `runner compare` gives it.
