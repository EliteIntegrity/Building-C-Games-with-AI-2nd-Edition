# John's Seventh Wickstand Playtest

30 November 2026, on the Desktop's "Playtest 13 (Wickdown and Wickstand)", the Windows release folder `Wickstand-0.6.0-windows` made at `878ab3d`: Wide Swing's bigger steps, two levels of 120 degrees (decision 23), Enter alone going again after a run once the results are shown in full, the crash log's line on the title in two, and Codex's Part 6 fixes. Its README asked whether Wide Swing is worth a pick now (3). One answer covered both games, so it's given whole in each.

His words, lightly edited:

> [...]
> [...] keep as is
> [...]
> [...] Yeah, just for the diversity. If it's suboptimal, then the player can work it out as part of the game. [...]
>
> [...]
> [...]
> The strike arc indicator is still wrong. Sometimes it strikes an enemy outside the indicator and sometimes it moves the indicator. It's both wrong and a poor mechanic. [...]

What the lead took from it, for Wickstand:

- **Wide Swing stays as it is now** (3), "[...]". A choice that's a little worse is for the player to find out in play.
- **The pick's arc is a failure, and stays one.** Chapter 28 drew it (decision 34), and John judged it in play, as that decision left it to him. He finds it wrong in two ways: the pick sometimes strikes a creature outside the drawn arc, and the arc sometimes moves. He also finds it a poor mechanic. On a long-term project he'd keep the arc and fix it. For the book, it's told as a failure and left as a challenge for the reader to fix.

**Why the arc and the pick part,** from the lead's reading of the code at `878ab3d`, for the book and the reader to check:

1. **A creature touching the caver is struck whichever way the pick swings.** `strikes()` in `src/rules/pick.cpp` counts any creature within `touchingGap` of the caver, even one behind it, and the arc doesn't show that.
2. **A creature is struck if any part of its body is in the sweep and its edge is within reach.** The arc is drawn from the caver's middle out to the reach, so a creature whose middle sits outside the drawn wedge can still be struck.
3. **The arc shows the aim of this moment, and the pick chooses its target only when it's ready to swing,** about once a second, at the creature nearest then. Between swings, as creatures move, the nearest one changes and the arc swings round to it. On the screen, `ArcAim::follow()` in `src/look/signs.cpp` turns the drawn arc toward each new aim over a few hundredths of a second, while the swing snaps.
4. **The test checked the wrong thing.** It holds `pickArc()` in `src/flow/arc.cpp` to the rules' aim at one instant. It can't see what a player sees over time, or the strikes the arc never shows.

Decision 24 of `REWORK PLAN.md` records John's verdict.
