# The Builder's Report, Chapter 12

19 November 2026. A fresh Claude instance (Claude Opus 5.5, as a Claude Code subagent), given the book's game with Chapter 12's contract committed as `ad5fe77`, its standing orders, and the brief in `brief.md`, which it read from that file, word for word. It was cut off once by the usage limit, partway through, and resumed after the reset. The harness's counters at its hand-back stood at 207 tool uses, 595,774 tokens and 1,753,621 ms, about 29 minutes of work. What it said, word for word:

---

Chapter 12 is in and every test passes, the earlier ones included: 300 test cases (36,003 assertions), the book's tests, the include check and the runner check, in both Debug and Release. I committed nothing, and I didn't change any shared header, contract, `docs/` file or data file. I also played both new foes. With the starting deck the Tunnel Worm is a fair fight, but the Swarm Mother is too harsh at 60 health; I'd lower her to 50.

## What I changed
- **Rules:** I implemented the contract as `Fight.h` describes it, all in the rules' own files plus one new one. `src/rules/Plans.cpp` handles how each enemy plans as the turn starts, its rules first, then its pattern and chances. Calling enemies in is in `FightEffects.cpp`. `checkSetup()` now refuses more than five enemies.
- **Loader:** it now reads chances, picks, rules and `summon`, with DATA.md's exact problem words, and the data's fingerprint includes them. It now reads all four files as JSON before checking any, because a card's `summon` names an enemy in enemies.json; problems are still reported file by file.
- **Fights to choose:** the choice screen offers the Tunnel Worm and the Swarm Mother, two foes to a line. Their save files are `worm-<seed>.txt` and `mother-<seed>.txt`, and `runner.exe worm` and `runner.exe mother` play them. I added both foes to our engine tests.
- **Screen:**
  - **Won't act:** a living enemy that won't act shows "Next: won't act" in any Light. In the Dark, only an enemy that will act shows "Next: hidden".
  - **Arrivals:** a called enemy gets an "Arrived" tab until you next end your turn, and the list of what happened reads "The left Drip Bat arrives, with 10 health".
  - **Crowded row:** before, a fourth enemy was drawn off the left edge of the screen. Up to three enemies still get the usual boxes. Beyond that, only the living are drawn, in narrower boxes with tiny text; the Mother's fights reached 11 enemies in the View.
- **AGENTS.md** now covers the new file, the new foes, the screen's rules and a way to take pictures without a window.

## Playing them with the starting deck
I played each foe by hand, seeing only what the screen shows. I also ran 2,000 seeded fights per foe with a simple player that sees only what you see. It comes in two styles: "careful" braces for what's coming before swinging, and "racing" swings first.

| Fight | By hand | Careful | Racing |
|---|---|---|---|
| Pale Crawler (for comparison) | — | 100%, 50 left, 4 turns | 100%, 45 left, 2 turns |
| Tunnel Worm | won turn 6 with 46; won turn 8 with 30 | 100%, 43 left, 8 turns | 100%, 28 left, 6 turns |
| Swarm Mother | won turn 7 with 20; lost on turn 8 | 0% | 71–74%, 10–14 left |

**The Tunnel Worm is fair.** It alternates striking and burrowing, and both show a turn ahead, so you brace when it will strike and swing when it will burrow.
- **What I'd change:**
  - **Health 36 → 30.** Fights take about 6 turns instead of 8, with about the same health lost.
  - **Drop or rework the below-half Burrow.** It nearly always fires on a strike turn, and then the pattern burrows again. That's two turns behind 14 Guard, which the starting deck (15 damage a turn at most) can't break. It adds about 1.5 turns and no danger.

**The Swarm Mother is too harsh.** The fight turns on killing her before her second call on turn 6. If you miss, four Bats are out, and because they're Drip Bats, every death (hers included) gives each living Bat 2 Might. All the batch losses came on turns 7 to 9. My lost fight went this way: two Shelters in a row, and on turn 8 I faced four Bats hitting for 20 a turn with 14 health.
- **What I'd change: health 60 → 50.** The racing player then wins 97.7% of the time and keeps about 23 of 50, and her two Drip Bats every third turn stay as the design says.
- **Other fixes I tested:** each of these gets the racing player to 99–100% wins:
  - 45 health
  - calling every fourth turn
  - one Bat per call
  - Bats without the frenzy

  Sting 6 changed nothing.

The contract's tests pin both enemies' numbers, so any of these is your change to make.

## Two things I noticed along the way
- **Lash shows "Attack 6" but hits twice.** The intention's number is one hit, so a player who doesn't know the Worm braces for half. Showing the hit count would mean changing the shared `View.h`.
- **The lamp never burned down.** Every fight I played or simulated ended in the Bright, because the two Trim the Wicks add about as much Light as the lamp loses each turn. So the new foes' hidden moves never matter with the starting deck.

## How to check
1. Build and run `ctest --preset windows-debug` as AGENTS.md shows; all four tests should pass.
2. In the game, choose the Swarm Mother and end three turns: the two new Bats have "Arrived" tabs. Let her call twice to see the narrower boxes.
3. "Next: won't act" can't happen in these four fights: her Bats arrive during the enemies' turn and plan as the next turn starts. Pictures 05 to 08 in `C:\LCPPBBG\WITH AI\pilot\out\ch12\pictures` show it, using a made-up card that calls a Bat during your turn.

The throwaway harnesses, variant data and hand-played saves are all in `C:\LCPPBBG\WITH AI\pilot\out\ch12`, which git ignores. I made them in this job, so delete them whenever you like.

## A Note on the Counters

Added 20 November 2026 by the lead. The counters above cover only the builder's second sitting. Its first ran from 16:46:04 to 16:51:37 with 72 tool uses, until the 5-hour usage limit stopped it, so the job took about 35 minutes and 279 tool uses. Its 595,774 tokens are right as given.
