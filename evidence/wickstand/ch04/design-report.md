# Wickstand's Design, Chapter 4

19 November 2026. A fresh Claude instance (Claude Opus 5.5, as a Claude Code subagent), given Wickstand's folder on `main` (`fb8dd6d`), its standing orders, leave to read the `prototype` branch with git and Wickdown's design, and the brief in `design-brief.md`, word for word. The harness's counters at its hand-back stood at 78 tool uses, 336,180 tokens and 1,892,373 ms, about 32 minutes. It wrote `docs/DESIGN.md` (4,451 words) and added two lines to `AGENTS.md`. What it said, word for word:

---

I've written the design in `C:\LCPPBBG\WITH AI\wickstand\docs\DESIGN.md`, on `main`, laid out like Wickdown's design. I also added two lines to `C:\LCPPBBG\WITH AI\wickstand\AGENTS.md` telling every session to read it, as the standing orders ask. Nothing is committed, and `git status` shows only those two changes.

**Your question about the bats.** I had a throwaway bot play the prototype's rules. It matches the prototype's own notes: standing still, it fell after 2.4 minutes, and by running away it won 7 runs in 16. A bot that fights as well as runs then played the same 32 seeds, choosing its upgrades in different ways:

| The bot took first | Runs won of 32 | Bats' share of the damage |
|---|---|---|
| Whatever came (at random) | 20 | 64% |
| Quick Hands | 12 | 61% |
| Wide Swing | 12 | 58% |
| Wide Swing, then Heavy Pick | 7 | 56% |
| Heavy Pick | 6 | 58% |

So a quicker swing wouldn't have saved you. It did no better than a wider one, and the bats did more than half the damage whatever the bot chose. Your picks did cost you something, though: every build that went after one upgrade lost to choosing at random. The bats themselves were the trouble:
- **Too many:** they were up to 28% of everything that came out of the dark. That's 160 to 200 bats in a run, with about 20 out at once.
- **No warning:** a quarter to a third of their hits came while they wheeled round after a swoop.
- **A missing tell:** the squeak before a swoop played only 6 times in 10.

**Kept:**
- **The pick:** it still swings by itself, with the same numbers and exactly the same whoosh.
- **The dark:** the light still shrinks from 150 to 58 pixels, with the eyes shining in the dark and the stalagmites' shadows.
- **The upgrades:** all eleven, plus Field Dressing, with their numbers.
- **The rest:** the rings of crawlers, Pale and Elder Crawlers, sparks, levels, glowcaps, ten-minute runs in one chamber, the screens, the controls, and art and sound made by code.

**Changed:**
- **Drip Bats:** they circle at the edge of the light and swoop one at a time. Before each swoop, the bat stops for 0.6 seconds, its eyes flare and it always squeaks. Only the swoop hurts. Afterwards the bat flutters, spent, beside you for a second, so you step aside and then step in.
- **Bats in pairs:** they come in pairs, as in Wickdown, with 2 out at first, rising to 8. When one dies, its mate takes the next swoop. The first pair in each run brings a banner saying how to beat them.
- **Balance target for bats:** they should deal a quarter to a third of the damage you take.
- **Crawlers:** they now get the whole spawn rate, since bats no longer take a share.
- **The two remains:** they're now cavers of Wickdown's lost expedition. Their lamps still hold oil, and each one you find gives 20 pixels more light, which gives you a reason to explore the chamber.
- **The lamp's hiss:** a quiet hiss that sputters as the oil runs low, so the sound follows the lamp, as Wickdown's does.
- **Kept between sessions:** your best time, your number of wins and whether the sound is off. The win count matters because once you've won, a best time of 10:00 can't improve.
- **The browser:** there's no quit there, and the title's key press is what lets the sound start.

**Dropped:** bats that hurt on any touch, bats as a fixed share of everything that comes out of the dark, and the squeak that played only sometimes.

**For you to decide:**
1. **Music:** the design has none. The drone, the drips, the lamp's hiss and the echo carry the mood, as they did in the prototype. I recommend leaving music out. Yes or no?
2. **Phones:** the browser version is for computers, because the 7-pixel text would be too small to read on a phone. I recommend leaving phones out. Yes or no?
3. **Difficulty:** the target is that a bot that plays sensibly wins 4 to 6 runs in 10, about what the prototype's bot did. I recommend keeping that. Yes or no?

The throwaway bot is in `C:\LCPPBBG\WITH AI\wickstand\build\design-check`, which git ignores. Running `bot.exe 32 h` there gives the table above again, and the folder is safe to delete.

---

## The Decisions

The lead, in John's place, said yes to all three recommendations: no music, no phones, and a sensible bot winning 4 to 6 runs in 10. Nothing needed changing, so nothing went back, and the design was committed as it stood.
