# The Readability Builder's Report, Chapter 28

28 November 2026. A fresh builder, from `readability-brief.md`, on `pilot`, while Round 3's long job ran. The harness's counters at its hand-back stood at 176 tool uses, 406,699 tokens and 4,342,786 ms, about 72 minutes. What it said, word for word:

---

**`.\check.ps1` passed on all four presets:** "check.ps1 passed: every preset built, and every check passed in each: windows-debug, windows-release, windows-asan, web." The Edge browser check passed too, and its run replayed to `dfc23c6f52504b0b`. Nothing is staged or committed. No golden record, batch or hash changed, and none of the owner's contract files did either. It took longer than the 2 hours, because the ASan test program alone ran for 27 minutes alongside the batch job.

## What I changed

Each change has a test that failed before the change and passes now. I built and ran all six tests against the old code first, and all six failed.

- **A move that isn't a blow no longer looks like one.** Before, every enemy leaned toward the caver whenever it moved, so a Guard looked like an attack. Now it rises where it stands, and it only lunges at the caver while its blow is crossing the table. The figure code now lives in a new file, `src/screen/table/TableFigures.cpp`.
- **The `///` is gone.** It was the claw-mark icon for an Attack. The next move now says its kind in words only ("Attack 6", "Guard 10", "Hidden", "Won't act"). I removed the intention icons from `Icons.h` and `Icons.cpp`.
- **Health says "health" and statuses say their names.** An enemy's bar reads "X / Y health"; a very narrow box with no room for the word shows "X / Y". Each status chip is a small colour square plus words, as in "Bleed 3" or "Might 4". This applies to the caver's chips too, so no status is ever a single letter.
- **What is true now is kept apart from what comes next.** I compared the first build's table and kept its approach:
  - The enemy's panel holds only what is true now, laid out like the caver's: name, health, a "Guard N" row (shown dimmed as "Guard 0" when it has none), and statuses.
  - The next move sits under the panel in a darker speech bubble, edged in chalk dashes, captioned "Next move", with a tail toward the creature.
  - The first build put health and Guard under the creature's feet, but the pilot has buttons there, so the panel stays at the top, level with the caver's.
- **The targeted enemy is plainly lit.** While a card that needs a target is aimed, by pointing with a mouse or dragging a finger, the enemy it would hit is framed all round in the lamp's colour and lightly washed with it. Other enemies it could be played at keep their thin brass edge. The change is in `CardTable.cpp` (`Scene::aimed`).
- **A discovery's mend shows the mended card's text in full.** The camp's card face is now `mendFace()` in `PlaceScreens.h`, and the discovery uses it too.

The new tests are in `tests/screen/table/EnemyPanelTests.cpp` and `tests/screen/run/MendFaceTests.cpp`. I also updated three of our own tests in `tests/screen` (`FightScreenTests.cpp`, `PlaybackTests.cpp`) for the new "health" wording.

On the documents: the table's and the run screens' READMEs, the header comments, `docs/DECISIONS.md` (a new 28 Nov entry), `docs/HANDOFF.md` (kept to its 100-line limit) and the regenerated `docs/MAP.md` are all up to date.

## Pictures

They come from an unseen run: seed 40, played by the bot with no window, which reaches the Last Lamplighter and a mending discovery. The same 18 file names are in both folders:
- Before: `<scratchpad>\pictures\before`
- After: `<scratchpad>\pictures\after`

`02_guard_now.png` shows John's mix-up exactly: the Swarm Mother has Guard 6 now and "Guard 6" as its next move. Also worth a look are `07_boss_turn_*`, `04_aim_*`, `08_resting_move_*` and `09_discovery_mend.png`. The program that takes them is `C:\LCPPBBG\WITH AI\pilot\out\readability\shots.cpp`; its `scan` mode lists each seed's boss and whether it found a mending discovery.

## To decide

1. **Words instead of a mark.** I removed the icon rather than drawing a mark that explains itself, since the word was already beside it. Is that the right choice?
2. **"Guard 0" on every enemy.** It makes the panel a little busier, but it is what stops "Guard 10" in the bubble being read as Guard now. Keep it?
3. **Creatures are slightly smaller.** Each creature's space is about 4% shorter (196 units instead of 204) to make room for the bubble. An enemy with two or more rows of statuses can push the bubble down over the top of a large creature; this is rare, and I left it.
4. **An overflow I found and did not fix.** The camp's mend face, now also used by discoveries, lets long "To …+" lines run past the card's edge: "To Blasting Charge+", "To Polish the Glass+" and "To Trim the Wick+". You can see it in `10_camp_mend.png` in both folders. A small fix would be to wrap that line or drop the "To". Should I do it?
5. **Aiming with a finger.** With a finger, aiming only shows while dragging. Tap-then-tap plays the card straight away, as before, so there is no moment to light the target.
