# The Seams Builder's Report, Chapter 19

26 November 2026. A fresh builder, from `brief.md`, in `pilot-table` on the branch `table`, holding the merged game, one of the two merge-day builders, with the lead's message mid-job passing on the data builder's three findings. The harness's counters: 214 tool uses, about 52 minutes and 492,387 tokens. What it said, word for word:

---

Everything in the brief and your three follow-ups is done, but `.\check.ps1` in my worktree still fails, on three tests that all pass once the data builder's data and a one-file contract fix are in. A scratch copy of my work plus `pilot-content`'s data plus that fix (with the hash list rewritten) passed `check.ps1` on all three presets, then was deleted. Nothing is staged or committed, and the contracts and `data/` are untouched.

## The failing contract test
**Why it fails:** "After a hard fight come more silver, a find, and the offer" gives the hero every find but Glowstone. The new data includes Blasting Caps ("Start each fight by dealing 4 damage to every enemy"). That kills both of the test's 3-health husks as the hard fight starts. The run goes straight to its rewards, so the test's first `play 0 0` is refused. Each branch passed alone because the run's branch never had Blasting Caps. I checked each of the new finds that act as a fight starts, plus Tally Stick: only Blasting Caps causes it.

**The fix I'm proposing (needs your OK):** the test keeps only three of the data's finds (Spare Wick, Old Helmet, Glowstone), so whatever `data/` holds later can't break it. It's one file, in `C:\LCPPBBG\WITH AI\pilot-table\out\seams\reward-test.patch`, and it applies cleanly with `git apply`. The hash list needs rewriting with it.

## What I built
- **Undo reaches the game.** The debug fight screen has a take-back kind, and a practice fight carries it out (Undo and Ctrl+Z both work). In a run, Undo is greyed out with "Every play in a run stands." and Ctrl+Z does nothing.
- **Practice fights open from the title.** The title has a third button, Practice Fights, which opens the old choice of fight. The 26 finds now go in two columns, and "One of every card" says only how many cards it holds, since the full list no longer fit.
- **One palette.** The table's `Palette.h` is now `src/screen/Palette.h`, used by the table, the run's screens and the debug screens. The debug pages now sit on the cave colour.
- **Continue in a run.** A run's fight now stays on the table once it's over, so the last blows and "You've won!" play out. Its button says Continue (also while pressed) and leads to the fight's end screen. Practice fights keep New Fight. Before this, a run cut straight to the end screen and the table's end was never seen.
- **Escape with a pile open** closes the pile. The four unused debug drawing files and `DebugDraw`'s fight layout are deleted.
- **Log and dev screen in a run:** I drove a whole run through the real game with no window. L and F1 work during and after the fight, and the dev screen's commands work.
- **The Unlit and The Lamp Thief:** a name that brings its own "The" keeps it on its own, and sentences never double it ("You play Pick Swing at the Unlit").
- **Reward screen:** under the cards it now says "Your deck has no limit, but a smaller deck draws its best cards more often, so taking none can be the better choice." Long names like "Close the Shutter" now fit on the reward cards too.
- **Runner:** `runner run <save>` replays a run's save and prints its hash. It matched the harness's hash, and the runner check now covers it without a golden record.

## Your three follow-ups
1. **Card names fit, by layout.** The cost badge is 24 instead of 28 and the name gets 118 units, so "Sledgehammer+" and "Trim the Wick" fit on one line. A longer name takes two Tiny lines, and the picture gives up the 12 units, so the text area stays where it was. The padding is 7, so "Attack, Used up" fits. A new test checks every card in the data at hand size, and a picture with the real font is at `C:\LCPPBBG\WITH AI\pilot-table\out\seams\pictures\00-cards.png`.
2. **Design-card test** now has the new Flare and Night Eyes texts.
3. **"The" names:** handled by the same naming change. The data builder's "The Unlit" shows as "The Unlit" alone and "the Unlit" mid-sentence.

## What `.\check.ps1` said
"check.ps1 FAILED: the windows-debug preset failed", with 3 of 556 test cases failing:
- the contract test above;
- the design-card test, because this worktree's data still has the old Flare and Night Eyes texts;
- the new fit test, on six texts (Embrace the Dark, Flare, Night Eyes, Rock Sack, Tin Whistle, Trotline) that the data builder has already shortened.

## What I chose
- **Finds colour:** finds get a teal of their own in the palette, since the run's old blue was nearly Guard's blue.
- **Escape in practice:** it steps back one screen at a time: the log, dev screen or an open pile first, then the fight goes back to the choice, and the choice goes back to the title.
- **The bar's note in a run** now shows only save errors, since Undo's greyed reason already says every play stands.
- **"Its hint"** I took to be the button's label while pressed; there was no other hint.

## For you to decide
1. May the reward-test patch and the rewritten hash list stand? I recommend yes.
2. Should there be a golden run record? I added none, because every data edit changes the fingerprint; I'd add one once the content settles.
3. The Lamp Thief: the data builder asked whether it should get its "The"; the code is ready either way.

## For `AGENTS.md` and `docs/`
- The ownership table is out of date.
- The game starts at the title, not the choice of fight. Only practice fights save as `<foe>-<seed>.txt`. Escape behaves as above.
- The shared palette lives in `src/screen/Palette.h`.
- The runner has `runner run <save>`, in `src/runner/RunReplay.cpp`.
- `DebugFight` is no longer an app of its own; the run game holds it.
- `src/game/RunGame.cpp` is at 498 of the 500 lines a file may have.
- The new harness is in `out/seams` (`shots.cpp`, plus `build-content` for drawing the data builder's data).
