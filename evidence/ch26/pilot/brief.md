Read `AGENTS.md` first, as always, and then `docs/HANDOFF.md`. This job is the bot that plays: what Chapter 26's contract asks, so the game can be played thousands of times with no window, and its balance measured in the next chapter.

You work in `C:\LCPPBBG\WITH AI\pilot`, on the branch `pilot`, and you're the only builder at work, so you may edit the documents yourself. The contract is in my commit `0749e08`: the rules in `docs/BOT.md`, the bot's header `src/bot/Bot.h`, the run's View in `src/rules/RunView.h`, and the tests in `tests/contracts/Chapter26Tests.cpp`, `Chapter26RunTests.cpp` and `Chapter26BatchTests.cpp`. Don't change any contract file. Read `docs/BOT.md` closely, since everything below comes from it, and the contract writer's report, `C:\LCPPBBG\WITH AI\evidence\ch26\pilot\contract-report.md`, whose section "What I left for the builder" lists the work.

The job:

- **The contract's tests.** Replace the stand-ins in `src/bot/Bot.cpp` and `src/rules/Allowed.cpp` with the real code, give the runner its `batch` command and `run --data`, and make every case pass, on Windows and in Node with the same counts, as `docs/SAME.md` asks.
- **The golden batch,** made with the Release runner, as the contract says.
- **A first batch.** Play 1,000 runs from seed 1 with the bot, and the same seeds by chance and by the first Choice, and report each: how many won, where the others ended and why, how long fights lasted, and how fast the batch ran.
- **The documents.** The runner's README and `AGENTS.md` get the batch command. `AGENTS.md` is at its 200 lines and `docs/HANDOFF.md` at its 100, so trim each first, without losing a rule.

Before each change, write a test that fails without it, wherever the tests can reach. Nothing you do may change a run: no golden record's hash may change. Keep the one command passing on all four presets, the browser check among them, make the map again, and bring the documents up to date, the handover among them. Don't commit. Report what you changed, the first batch's numbers, and anything you'd like decided.
