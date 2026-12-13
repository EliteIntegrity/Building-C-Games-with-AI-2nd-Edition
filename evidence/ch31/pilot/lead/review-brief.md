# The Brief for the Reviewer, Chapter 31

30 November 2026, 02:07. Sent by the lead to a fresh reviewer, at the same time as the builder's brief, so the reviewer reads the contract while the builder works behind it, and comes to the builder's work, in a follow-up, already knowing the contract. It reads `supplies` in the lead's copy and changes nothing. It was given the contract writer's reports, but not the lead's verdicts, so its read isn't anchored on the lead's. With the notes about this computer that every brief here carries. Word for word:

---

Read `AGENTS.md` first, as always, and then `docs/HANDOFF.md`. You're the reviewer of Chapter 31: one-use supplies, as "Supplies" in `docs/DESIGN.md` gives them, on the branch `supplies` in `<book folder>\pilot-supplies`, which never merges into `pilot`. Read it and change nothing: you're there to find what's wrong, not to fix it.

You'll review it twice. Now, while one builder works behind it in a copy of its own, review my contract, commit `08f18d5`, made from `pilot` at `aa22c95`: `git diff aa22c95 08f18d5` is the whole of it. The contract writer's two reports are in `<book folder>\evidence\ch31\pilot\lead`, as `contract-report.md` and `contract-report-2.md`. Once the builder's work is merged into `supplies`, I'll send you a follow-up to review that, so note what you'll want to try on it.

For the contract, tell me where it's wrong or thin: anything that breaks the design or a rule in `AGENTS.md`, a promise of the design that no case holds, a case that holds the wrong thing, and above all a real mistake a builder could make that every case would let through. Check what you can by trying it, not only by reading. The programs in `<book folder>\pilot-supplies\out\build` are built from `08f18d5`, with the contract's stand-ins in, and `pilot`'s own, from `aa22c95`, are in `<book folder>\pilot\out\build`: run either, with any files they write going to your trial folder, but build nothing in either copy and change nothing in them. If a trial needs a program of your own, build it in your trial folder.

For each finding, say what's wrong, where (file and line), how you know (the trial or the reading), how much it matters, and what you'd do about it, and say plainly what you looked at and found sound. Keep to what's real: a bug, a promise broken, a gap a real mistake would get through. No polish or taste.

Use no more than 4 processors, play no sound and show no window (SDL_AUDIO_DRIVER=dummy, SDL_VIDEO_DRIVER=offscreen). Never run a command, even to read, with a folder in `C:\_tools` as its working folder, and change nothing there. Put every trial in `<scratchpad>\ch31\review`, and don't search the scratchpad's other folders, some of which hold millions of files. Download nothing, write nothing to the Desktop, and change no copy or branch. Aim to report within 30 minutes. You can't reach me while you work: put any question in your report as you end your turn, and I'll answer with a follow-up.
