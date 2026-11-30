# The Lead's Decisions on Wickstand's Evening, Chapter 28

28 November 2026, as decision 18 of `REWORK PLAN.md` has it, from the evening builder's report (`builder-report.md`) and its trial of the bot's reaction time. The builder wrote them into the game as decision 34 of `docs/DECISIONS.md`, and the follow-up (`report-followup-1.md`) made the tally they asked for.

- **The bot's reaction stays at a quarter second.** John's own records showed his keys don't answer a tell at all: he was nearly always walking already, so a longer reaction would measure nothing a person does.
- **No more balance changes to Wickstand in Part 5.** The bot is a careful beginner: it fells about 50 creatures a minute where John fells about 190, and reaches level 10 where he reaches 24. So John's play is the measure, and the bot's numbers are a floor.
- **The swing arc stands,** for John to judge in his next playtest.
- **The win aim is read as met:** 816 of 2,000 seeds, 40.8%, at the floor of 4 to 6 in 10, and not by a margin chance couldn't take away.
- **No full rerun of the long job,** since only the runs that took Long Haft play differently, and replaying just those was checked byte for byte.
- **A tally in the replay tool,** `replay --tally`, so John's next records are measured by one command rather than a trial.

The lead ran `check.cmd`, which passed on all four presets. Committed as `f949344`, with "Wickstand (playtest 5)" put on John's Desktop.
