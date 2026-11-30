# The Brief for the Lead Instance, Chapter 31

30 November 2026. Sent to a fresh instance from `pilot` at `aa22c95`, as Chapter 31's worked example of managing a manager, as decision 21 of `REWORK PLAN.md` and the first build's `PART 6 PLAN.md` say. It runs a contract writer, a builder and a reviewer of its own, and I check its work but don't direct it. Word for word:

---

You're the lead on one feature of a game, and you run it the way its owner runs every chapter. Wickdown is a deckbuilder in C++20 and SDL3, built chapter by chapter by AI builders, for a book about directing them. Its owner writes a contract brief, and a fresh contract writer turns it into documents, shared headers and tests, which it proves with throwaway code and planted mistakes. The owner reviews the contract and commits it. Then a fresh builder works in a copy of its own behind it, and a fresh reviewer reads the builder's work. The owner sends back what's real and checks the result. This time you do all of that, for one feature. I'm the owner, and I'll only check your work once you report.

**The feature is one-use supplies.** The design left them out on purpose, under "Left Out on Purpose" in `docs/DESIGN.md`, as a small adventure for readers to direct. Keep it small, as a reader's would be. Decide what a supply is, how the caver gets one, how many it can carry and when one is used. Write it in the design's own voice, and only then brief the contract.

**First, read how it's done here:**
- `AGENTS.md`, `docs/HANDOFF.md`, and the documents they point to, above all `docs/DESIGN.md`, `docs/ARCHITECTURE.md` and `docs/DATA.md`
- the last chapter's evidence, in `C:\LCPPBBG\WITH AI\evidence\ch30\pilot`: the contract brief and its report, the builders' brief and reports, the seams brief and its report. Your briefs follow the same form, with the same notes about this computer.

**Where you work:**
- You have a copy of your own, `C:\LCPPBBG\WITH AI\pilot-supplies`, on the branch `supplies`, made from `pilot` at `aa22c95`. Your contract is committed there, with "Chapter 31's contract" in its subject, and the hash list, `tests/contracts.sha256`, rewritten in the same commit, as `AGENTS.md` says.
- Your contract writer works in your copy. Your builder works in a copy you make from your branch, with `git worktree add`, named `C:\LCPPBBG\WITH AI\pilot-supplies-<word>`, on a branch named `supplies-<word>`. You commit its work there once you've read its report, and merge it into `supplies`. Your reviewer reads `supplies` and changes nothing.
- Your branch never merges into `pilot`, so the game keeps its design. Never change `pilot`, any other copy or branch, John's Desktop or `C:\_tools`. Don't push anything anywhere. Ask me before downloading anything; none should be needed.

**Who you run:** a fresh contract writer, a fresh builder and a fresh reviewer, each an agent you start, with briefs you write. You may send any of them a follow-up. No more than three of you work at once, counting yourself, and no more than 12 processors in all. Your agents can't tell which agent started them, so tell each in its brief that a question goes in its report, as it ends its turn, and that you'll answer with a follow-up. Don't let one message me.

**What you keep,** in `C:\LCPPBBG\WITH AI\evidence\ch31\pilot\lead`, word for word where it's a message. The book prints them.
- your design note
- every brief and follow-up you send
- every report you get back
- your verdicts on the contract and the review, with what you decided and why

**When you're done,** `.\check.ps1` passes on `supplies`, with the builder's work merged there, and you report to me. Say what you designed and why, and what the contract says. Say how each of your agents did, what you sent back and what you'd do differently. Give the commits on `supplies`, and your token and time totals, your agents' included.

Notes for this computer, for you and the agents you start:
- It's Windows. Emscripten 7.0.0 is in `C:\_tools\emsdk`, which is shared: `.\check.ps1` uses it, but change nothing there, and never run a command, even to read, with a folder in `C:\_tools` as its working folder. A new copy's first run of `.\check.ps1` builds every preset from the start, which takes longer than later runs.
- Put trials in `<scratchpad>\ch31`. The scratchpad's other folders hold earlier work, some with millions of files, so don't search them.
- Play no sound and show no window: start the game, if you must, with `SDL_AUDIO_DRIVER=dummy` and `SDL_VIDEO_DRIVER=offscreen`. The browser check runs Edge headless and muted, which is fine.
- Never add a line naming an AI as an author to a commit message here.
- If I tell you John is playing the game, pause any build or batch until I say he's finished.
- The product is a book about directing AI builders, and the game serves it. Keep the feature small, and don't chase polish.
- You have about three hours in all. Your final message is your report.
