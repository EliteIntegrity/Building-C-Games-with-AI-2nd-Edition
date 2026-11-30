# John's Second Playtest of the New Game

20 November 2026, on the game as Chapter 13 left it (`14e51c6`), built in Release in a separate copy and put on his Desktop as "Wickdown (playtest)". He played six practice fights, all with the starting deck: three against the Drip Bats, two of them with the Old Helmet, and one each against the Pale Crawler with the Old Helmet, the Swarm Mother and the Tunnel Worm. The game saved each fight's record, and the six records are beside this note, as the game saved them.

His words, as he sent them:

> Old helmet is a great start against a modest attacking enemy (pale crawler), especially when you start with 3 attacks in the pile. Getting the gist of how to beat each monster as an isolated test. The real test will be surviving a run.
>
> Swarm mother is genuinely tough. [...] Fight lost! [...]

**The answer to his question:** at most five enemies are alive at once (`MOST_ENEMIES` in `src/rules/Effect.h`), so the Mother and four bats. But each new bat takes the next place, after the dead ones as well as the living, so the row of places keeps growing through a long fight. His "2 rows" note goes to Chapter 17's card table, with the rule that the living must always fit.

He also asked, in the same message, for the first build's comments on taking a card back to be reused, which decision 14 of `REWORK PLAN.md` records: the rule comes with Chapter 16 and the button with the card table in Chapter 17.
