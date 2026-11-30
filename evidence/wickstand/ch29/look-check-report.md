# Wickstand's Look Check, the Checker's Report, Chapter 29

29 November 2026. A fresh instance, from `look-check-brief.md`, read-only, with its pictures and README in `look-check`. On what it found, the lead decided: the run's end, which reads worse than both references, is fixed in a small job; the prototype's glowcaps and drips, which would be rule changes, aren't brought back; the shadow at 9:50 stays, since John won on the smaller lamp; and the bot no longer sees a creature in a stalagmite's shadow, as decision 35 promised, with the win aim measured again. The harness's counters: 189 tool uses, about 25 minutes and 403,940 tokens. What it said, word for word:

---

I've finished the check and written the report. No later change undid anything the owner approved. One screen does read worse than both references: the run's end. Nothing changed in `wickstand`, which is still clean on `main` at `6bd3ee3`, and nothing changed in `C:\_tools`.

The pictures are 23 side-by-side comparisons, all at 1280×720 like the references. They come from three kinds of run, all drawn by the game's own flow and look with no window and no sound:
- **Seed 7:** Chapter 21's own script played again, using the dev screen for the skip to 2:30 and the fall. The replay tool's fingerprint matches the one the picture program printed (`a502bf98…`).
- **John's fifth-playtest record:** his win at level 25, made again step by step. Its record came out identical to his, and its fingerprint matches what `replay.exe` gives for his record (`941987c0f244d3e1`).
- **The bot's runs:** three records from the batch tool, leaning to Wide Swing, Backswing and Long Haft, for Chapter 28's arcs. These weren't checked against their records to the end, because their pictures came first; they use the same follow logic that passed on John's run.
- **The web build:** pictured in headless, muted Edge as a phone held sideways (844×390 at 3×).

**What I found:**
- **Nothing has drifted the way Wickdown did.** Seed 7 draws what Chapter 21 drew, at the same times: the same chamber, banner, crowd, swarm, and the fall at 2:53. Chapter 28's arc, tell and tints are on top and look as they did. Decision 35 moved the look's numbers into `flow/shown.h` without changing any of them.
- **Worse: the run's end.** The "A new best!" and "Runs won" lines the save added after Chapter 21 now run onto the scene. On a win, "Runs won" sits on top of the caver; after a fall, both lines sit among the fallen caver's eyes. The prototype drifted the view up and listed the upgrades taken between the text and the caver.
- **Still missing from the prototype:** the glowcaps and the drips. These are already on the handover's list.
- **Darker end, on purpose:** the lamp now ends at 48 pixels rather than 58 (decision 33), and John won on it. At 9:50 a stalagmite's shadow can black out about a third of the light that's left.
- **Better now:** the cards (numbers now and once taken, and the upgrades taken beneath), the pick's arc, the bat's tell, the tinted crawlers and the title's help line.
- **Not drift:** on a phone the text is small (about 7.6 points), but the design leaves phones out.

**What I'd do:**
1. **The results job (about 200–300 lines with tests):** drift the view up after a fall and a win, list the upgrades taken using the code the cards already have, and add the 3.4 and 4.5 second timing. It's look and flow only, so no golden run changes.
2. **Glowcaps and drips (medium, about 100–250 lines each):** these are rules changes, so each raises the version.
3. **The shadow wedge (small, about 20–40 lines):** ask John whether to soften it now that he's played to 10:00 with the smaller lamp.

One finding outside the look: the bot treats a creature inside a stalagmite's shadow as seen, though the screen draws it dark. Decision 35 meant to close gaps like this, so it's the lead's call. It's small.

One slip of mine: I stopped the first pass of John's run by mistake after its tenth picture. A second pass followed the record again and took the last five pictures, and it passed the record check.

Everything is in `C:\LCPPBBG\WITH AI\evidence\wickstand\ch29\look-check`:
- README.md
- 01_title.png … 23_web_cards.png
- now (every current picture at full size)
- tools (the picture program, plans, records and pairing scripts)
