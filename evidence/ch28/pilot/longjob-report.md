# The Long Job's Builder's Report, Chapter 28

27 November 2026. A fresh builder, from `longjob-brief.md`, in both games. The harness's counters: 86 tool uses, about 38 minutes and 257,105 tokens. What it said, word for word:

---

Both one commands pass. **Pilot `.\check.ps1`:** "check.ps1 passed: every preset built, and every check passed in each: windows-debug, windows-release, windows-asan, web", with the browser check passing in Edge (18 minutes). **Wickstand `cmd /c ".\check.cmd"`:** "check: all 4 presets built, and every check passed with each".

Both jobs are written, tried with fewer seeds and stopped on purpose mid-way. I didn't start either real run. Nothing in the games' code, rules or data changed, and nothing is staged or committed.

## The commands and how long they take

| Game | Folder | Command | Time | Disk |
|---|---|---|---|---|
| Wickdown | `C:\LCPPBBG\WITH AI\pilot` | `powershell -ExecutionPolicy Bypass -File tools\longjob.ps1` | about 55 minutes | about 14 GB |
| Wickstand | `C:\LCPPBBG\WITH AI\wickstand` | `tools\longjob.cmd` | about 2 hours | about 1 GB |

- **Wickdown:** the 2,000-seed trial played all 166 batches in 5.1 minutes and checked them in 3 seconds. The time grows with the seeds, which gives about 55 minutes for 20,000.
- **Wickstand:** the 20-seed trial played its 520 runs in 2.3 minutes. The real job is 26,000 runs, which gives about two hours.

Each job writes to its own folder outside the repository (`C:\Temp\wickdown-longjob`, `C:\Temp\wickstand-longjob`). Each prints a progress line as each batch ends and keeps the same lines in progress.txt. At the end it writes its checks and its table into results.txt. Running the same command again carries on, or just checks and prints the table again.

## What the trials showed

- **Both small runs:** every check passed and each printed its table.
- **Stop tests:** I killed each job hard mid-way, which left 18 programs still running and 18 half-written batches or parts.
  - Run again, each job stopped those programs and threw away the half-written work.
  - It carried on: Wickdown from batch 37 of 166, Wickstand with the 41 parts left of 52.
  - Every check passed afterwards, and Wickstand's numbers matched the run that wasn't stopped.
- **Wickdown's 2,000 seeds (a trial only):** the base batch won 21.2%, and all three targets were yes. 26 cards were judged worse when taken, and 19 of those are cards the bot plays when it can, so "No card is better left untaken" came out no.

## Decisions for you

1. **Run the jobs one after the other, not together.** Each takes 18 processors. In one window: `cd "C:\LCPPBBG\WITH AI\pilot"; powershell -ExecutionPolicy Bypass -File tools\longjob.ps1; cd ..\wickstand; tools\longjob.cmd`, about 3 hours in all.
2. **"All but two of the cores":** I took this as the processors Windows counts, so 18 of 20. This machine has 12 physical cores; if you meant those, add `-Workers 10`.
3. **Output folder:** I chose `C:\Temp`, not the system's temporary folder, because Windows' automatic clean-up (Storage Sense) can empty that before morning. Is that all right?
4. **Wickdown's run records:** the job keeps all 3.3 million of them, about 14 GB, so any number can be recounted. I'd keep them; deleting them after counting is easy to add.
5. **Wickstand's take and never batches take the cards at random**, as decision 33 judged them. There's no compare tool, so the job judges each pair with Wickdown's rule (two standard deviations) next to the 3-to-8-in-10 aim. That rule is my choice; please confirm it. The job doesn't measure standing still or the bats' share; neither was in the brief.
6. **The Seep Flask:** at 20,000 seeds it will probably have endless runs. `docs/BALANCE.md` saw 2 in 10,000. If so, its verdict shows as void, with the seeds named.
7. **`docs/BALANCE.md`'s "How Fast" section is out of date.** It says the runner plays 3,150 runs a minute; it now plays about 32,000 alone. That file is part of the contract, so I left it for you to change.

## Files

Pilot:
- New: `tools\longjob.ps1` (pilot had no tools folder, so I made one) and `docs\LONGJOB.md`
- Changed: `AGENTS.md`, one line extended to keep it at its 200-line limit, and `docs\HANDOFF.md`. In HANDOFF I also replaced the stale "not yet committed" line about the mended cards; they're in 76418c1 and 12c5f7f.

Wickstand:
- New: `tools\longjob.cmd`, `tools\longjob.ps1` and `docs\LONGJOB.md`
- Changed: `AGENTS.md`, `docs\ARCHITECTURE.md`, `docs\HANDOFF.md`, and `docs\MAP.md`, which the map command wrote again.

The trials' folders are still in `%TEMP%\wickdown-trial` (about 1.5 GB) and `%TEMP%\wickstand-trial`. Both can be deleted.
