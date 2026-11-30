# The Balance

How the game's numbers are judged, and how they're changed. It's the owner's contract, from Chapter 27. The bot's batches, as `docs/BOT.md` says, give the numbers, and John decides every change.

## The Numbers

The runner reads a batch back, replaying its records, and gives these numbers for it:

- how many runs won, and the level each of the others ended on
- for each card, how often it was offered, how often the bot took it, and how the runs that took it did
- the same for each find
- how many turns the fights lasted, and how much health each cost, by level and by encounter
- how often each kind of place came up, and how many maps had none of a kind
- the silver each run earned, and what it spent it on

Each rate comes with its noise: how far it would move by chance alone, over that many runs. A difference smaller than its noise isn't a finding.

## Judging One Card or One Find

How the runs that took a card did says more about the bot's rules than about the card, since the bot picks cards by its rules. So a card is judged by two batches over the same seeds. In one, the bot takes it whenever it's offered, and in the other it never does. A find is judged the same way, by runs that start with it against the same runs without it. For that, the runner's batch can start every run with a find.

## John's Seeds

The bot plays the seed of each of John's whole runs, so its results sit beside his:

| Seed | Playtest | How John's run ended |
|---|---|---|
| 2753983703 | 5 | He fell on level 11. |
| 3154959809 | 6 | He won, after one heal from the dev screen on level 10. |
| 1471989926 | 8 | He fell to the boss. |
| 877512700 | Chapter 27 | He fell to the boss. |
| 1148893498 | Chapter 27 | He fell on level 11, to a Blind Eel. |

The data has changed since the first, so it may no longer be the run he played. The runner says which of his saved records still replay to their hashes. Five runs are too few to measure anything, so they're a check that the bot is in his range, not a measurement.

## Trying a Change

- **A change is tried on a copy of the data,** never on the data itself, until John decides. The runner reads the data beside it, so a copy of the runner with a copy of the data, in a folder of their own, tries a change without touching the game.
- **Each change is a proposal,** in one list for John. It says what changes, which question it answers, and the numbers before and after, over the same seeds.
- **Most changes are data,** to `tuning.json`, `cards.json` and the others. A new rule is code, and a change to the owner's contract, so the owner writes it.

## The Targets

John chose these after round 1, on 15 November 2026. Round 1 found that the bot plays at least as well as he does on his own seeds, so it plays better than an amateur. At the plan's first targets, 1 run in 5 to 1 in 3 for the bot, a player like him would hardly ever win.

- The bot wins about 2 runs in 5.
- Most of the difficulty is on the way down. Fewer runs reach the boss than round 1's 89%, and those that do arrive weaker, while the boss stays as it is.
- No card is in nearly every winning deck, and none is better left untaken.

John's own play has the last word.

## Round 1

Round 1 measures, and changes nothing in the data or the rules. It ends with the numbers, an answer with numbers to each question waiting for this chapter, and the list of proposals.

## Round 2

Round 2 makes the changes John agreed to after round 1, as `docs/DESIGN.md`, `docs/BOT.md` and the data say. It measures each change on its own, then all of them together, over the same 20,000 seeds, and tunes the way down to the targets. It tries the lamp's fall, `lampFall` in the tuning, beside raising the enemies' damage, and John chooses between them. It ends with his playtest.

John chose on 15 November 2026, from round 2's numbers. Trim the Wick costing 1 overshot: with it the bot won only 29%, and the difficulty landed on the boss. So Trim the Wick stays free, and the enemies on the way down hit 15% harder, with the boss as it was. The bot then wins 41%, and reaches the boss in 76% of runs, with 37 health. The lamp's fall stays at 0, and the rules' version goes to 2, since the rules changed.
