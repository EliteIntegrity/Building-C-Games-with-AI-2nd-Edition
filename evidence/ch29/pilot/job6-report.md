# Job 6's Builder's Report, the Rest of the Table, Chapter 29

29 November 2026. One of four builders at once, from `look-jobs-brief.md`, in the worktree `pilot-look-table-rest`, on the branch `look-table-rest`. The lead looked at its pictures and committed it on its branch, to merge with the other three. On its questions, the lead decided: its three lines in `TableEffects.cpp` stay in this job; the darker red for the damage to come stands, since a pale one wouldn't let the words read; the second help line may be left out where it can't fit; and the seams pass after the merge lines Undo's reason up with the help lines, keeps "Draw" clear of the card back's diamond, and colors the reward's and trader's card banners by kind too. The harness's counters: 188 tool uses, about 75 minutes and 443,089 tokens. What it said, word for word:

---

Job 6 is done and not committed. `.\check.ps1` passed on all four presets (windows-debug, windows-release, windows-asan and web) and the browser check in Edge, in 40 minutes at 4 processors. No golden record or batch changed. It took about three hours, not the two and a half I aimed for; the full check from a fresh worktree at 4 processors took 40 minutes of that.

## What changed

- **Card banners by kind:** each card's name banner is oxblood for an attack, slate blue for a skill and olive for Gear, with a thin brass line on top. The name reads at better than 4.5 to 1 on each. The mend screen uses the same cards, so it changes too.
- **Piles:** the draw pile and the discard pile are stacks of rounded card backs, with a brass line inside and a diamond. There are up to three backs, or an empty slot when the pile is empty. Each pile keeps its name and the book's large count, on a plate. Every back stays inside the pile's box, so a click anywhere on it still opens it.
- **First turn's help:** two lines on plates under the bar say "Click a card to pick it up, or drag it to play it." and "Over each enemy is the move it makes when you end your turn." They sit under Undo's reason when that shows. Each line is drawn only where it stays at least 4 units clear of every enemy's next move and name. The lines hide once a card is picked up.
- **Aim line:** while a picked-up card is aimed at an enemy, a line in the lamp's colour sits over that enemy's next move and says, for example, "Pick Swing at the Pale Crawler: Deal 5 damage". The words are the card's own.
- **Lost fight:** the table dims as the loss comes in. A framed "You lost" dialog with Continue (or New Fight in practice) sits low in the middle, over the hand and below every creature, so it covers no name and nothing under any creature's feet. Clicks land on its button; End Turn's old place no longer leaves the fight. A won fight keeps its banner.
- **Undo:** it is hidden in a run, along with its reason, and a press where it would be lands on the table. In practice and the dev screen's fights it stays, and its reason is now centred in its place under the bar, on a plate.
- **Health bars:** they are a deep red. On the caver's bar, the health the shown attacks would take is a darker red, with a pale line where health would end. The words read at 4.5 to 1 or better on every part except that 2-unit line.
- **Raised card:** a hovered or picked-up card now rises 24 units instead of 36, so its top stays 4 units under every health bar.

Tests came first. The 8 new test cases and the changed Undo check all failed before the code, as shown in `%TEMP%\wickdown-job6\tests-before-change.log`. All 867 test cases pass now.

## Files outside what I own

1. **`TableEffects.cpp` (Job 4's file), 3 lines.** The brief places the end-of-fight banner in `CardTable.cpp`, but it is actually drawn in `drawEffects()` in `TableEffects.cpp`. Without this change, "You've lost." would still lie across the creatures' names. I made the banner draw only for a won fight. This part of the file is far from the short-box branch Job 4 is removing, so it should merge cleanly. If you'd rather Job 4 owned this change, it's those 3 lines.
2. **`CardTable.cpp`:** besides the end drawing, one statement in `sceneOf()` that says whether the fight allows Undo at all.
3. **`CardTableInput.cpp`:** in `spotAt()`, the lost dialog takes presses and its button acts as End Turn, and a run has no Undo spot.
4. **`TableDraw.h`:** a new `hasUndo` field on the scene, plus declarations for the help, the lost dialog and two small checks.
5. **`TableLayout.h`:** `LOST_DIALOG` and `LOST_BUTTON`, next to the buttons.
6. **`Palette.h`:** `HEALTH` is now red, with its comments updated.
7. **`tests/screen/FightScreenTests.cpp`:** the run's Undo check now expects no Undo and no reason.

The two CMake lists, the table's README, `DECISIONS.md` (a new 29 November entry), `HANDOFF.md` (99 lines) and `MAP.md`, rewritten by the docs check, are also updated. New files: `src/screen/table/TableHelp.cpp` and `tests/screen/table/TableRestTests.cpp`.

## Pictures

There are 12 before-and-after pairs in `%TEMP%\wickdown-job6-pairs`, before (f207a80) on the left and after on the right, each with a small copy and `compare.txt`. The raw pictures are in `%TEMP%\wickdown-job6\shots-before` and `shots-after`. I drew them with Job 0's seeded program in my own copy, `%TEMP%\wickdown-job6`, using Job 2's plans. Only the second click of `p_end2` changed, to (640, 654), since Continue is now in the dialog.

Of 20 pictures, the 10 of the card table differ, plus the mend. The run's end is pixel-identical after clicking Continue in the dialog. The title, map, reward, trader, camp, discovery, journal and dev screen don't change at all. I didn't make a phone pair.

## How it reads beside the first build's

The banners, the card-back piles, the first turn's teaching and the dimmed lost dialog now read like the first build's. Everything keeps the book's text sizes, and the help is in words rather than marks. The lost fight is better than the first build's, which covered the creatures: The Unlit and its name stay visible above the dialog. The help lines are wide and sit under the bar, as the first build's did, but in the book's larger text they are heavier.

## For you to decide

1. **The `TableEffects.cpp` change** (item 1 above): keep it in this job, or have Job 4 make it.
2. **The damage-to-come mark** is a darker red rather than the first build's pale stretch. The pale one would leave the words below 3 to 1 against the bar.
3. **Practice against The Unlit:** under Undo's reason there's no room for the second help line above its bubble, so that line is left out there. Everywhere else both lines show.
4. **Small looks:** Undo's reason is centred on its own place (x 548) while the help lines are centred on the screen (x 640), so they don't quite line up. The pile's "Draw" crosses the top of the diamond on the card back.
5. **The book's text:** Chapter 19's greyed Undo in a run, and Chapter 28's account of the table's banners and health bars, now differ from the game.
6. **Reward and trader cards** are drawn in `RunDraw.cpp` (Job 7's file) and still have dark banners. They could take the same kind colours later.
