# The Builder's Report, Chapter 17

26 November 2026. A fresh builder, from `brief.md`, in `pilot-table` on the branch `table`, one of three builders working at once. The harness's counters: 119 tool uses, about 37 minutes and 399,612 tokens. What it said, word for word:

---

The card table is built and `.\check.ps1` passes on the final code, with nothing staged or committed. One thing doesn't reach the game yet: Undo and Ctrl+Z work on the table and in its tests, but in the game they do nothing until you OK a small change outside my files (decision 1 below).

## What I built
The table is in `src/screen/table` (namespace `screen::table`), and `screen::debug::FightScreen` now just passes everything through to it. The public part of `FightScreen.h` is unchanged; only its class comment and private part changed.

- **Layout:** the caver's panel on the left (health bar, Guard, Stamina with pips, status chips, finds, Gear in play), the lamp along the top bar with 10 pips, the enemies in the middle, Undo beside End Turn, and the hand between the draw pile and the discard pile, with a small used-up pile under the discard.
- **Enemies:** up to 3 living fit in one row of tall boxes. From 4 they go into two rows, first row the fuller (3+2 or 2+2), and up to 7 still fit. A dead enemy falls and then leaves, so the living always have the room.
- **Intention icons:** claw marks in red for an attack, a blue shield for a Guard move, a lime spark for a trick, a dim "?" for what the Dark hides, and a dash for "won't act". Under each intention is the move's name and its parts, coloured by meaning ("Swoop 3 + Might 2"), and "hits twice" where it applies.
- **Playing a card:** click to pick it up, then click an enemy, or anywhere above the hand for a card that needs no target. Dragging there works too. A mouse and a finger use the same events.
- **Explanations:** pointing at something, or a long press (450 ms) for a finger, explains it: intentions, statuses, finds, Gear, the Light, Guard, Stamina and health. A long press on something explainable isn't a click.
- **Piles:** clicking the discard or used-up pile shows each card in order. Clicking the draw pile shows each kind once, sorted by name, with a count, so its order stays secret.
- **Undo:** it reads the fight's `canTakeBack()`. When it can't be used it's greyed, with `takeBackRefusal().text` beside it, such as "Trim the Wick drew a card."
- **Playing out the events:** the table replays each choice's events one at a time, starting from the fight as it was before the choice. Cards fly, hits shake and flash, numbers float, enemies lunge, arrive from above and sink as they fall, the lamp flickers to its new Light, and turn and end banners show.
- **Check against the View:** when a replay ends, its numbers are compared with the View. A Debug build shows any mismatch in the note line. A test plays whole fights against all four foes, watched and skipped, and finds no mismatch.

## Choices I made
- **The lamp lights the cave and the enemies' pictures**, not the numbers, cards or buttons, so the creatures sink into the dark while everything stays readable.
- **A press during a replay finishes it at once.** On End Turn, Undo or Fight Log it then presses that button. Anywhere else it does nothing more, because the hand has just moved.
- **Health bars are dull bone, not red**, since red means damage.
- **An enemy's next intention appears when the replay ends**, because only the View says what it plans. Until then an enemy that has moved shows "Done".
- **A card that needs a target, clicked above the hand but not on an enemy, goes back to the hand.**

## Where every timing lives
All of them are in `src/screen/table/Timings.h`:
- `PACE_PERCENT` speeds up or slows down everything at once.
- `timingOf()` holds each event kind's gap before the next event and how long its animation runs.
- The other constants are `LONG_PRESS`, `SHAKE`, `FLICKER` and `END_BANNER`.

Distances (drag start, lunge, drop-in, how far a number floats) are in `TableLayout.h`, and every colour is in `Palette.h`.

## Pictures from an unseen run
They were made with SDL's software renderer and no window, by a throwaway harness in `out/ch17-table` (git ignores `out/`). All are in `C:\LCPPBBG\WITH AI\pilot-table\out\ch17-table\pictures\`. The most useful:
- `01_game_bats.png`: the real game, started unseen and clicked through to a bats fight.
- `03_bats_picked.png`: a Pick Swing picked up.
- `05_bats_hit_lands.png`: a hit landing, part way through the replay.
- `08_bats_tip.png`: an intention explained.
- `09_bats_end_turn_*.png`: the enemies' turn being played out.
- `11_bats_discard_pile.png` and `12_bats_draw_pile.png`: the two pile views.
- `15_crawler_undo_refused.png`: Undo greyed, with the rules' reason.
- `16_worm_light_3.png` and `16_worm_light_0.png`: the Dim and the Dark.
- `17_mother_crowd.png`: the Swarm Mother's crowd in two rows.
- `20_falls.png` and `21_won.png`: an enemy falling, and the win banner.

## What `.\check.ps1` said
"check.ps1 passed: every preset built, and every check passed in each: windows-debug, windows-release, windows-asan." All 10 CTest tests passed. The only files I changed outside the new table files are `FightScreen.h` and `.cpp`, `tests/screen/FightScreenTests.cpp` and the two `table/CMakeLists.txt` files.

## Decisions for you
1. **Undo can't reach the game without a change I may not make.** `FightScreen::Asked` has no kind for taking back, and its public part is frozen. The game's `src/game/DebugFight.cpp` also isn't mine. The fix is one new kind plus a three-line case in `DebugFight.cpp`, written out in `out/ch17-table/takeback.patch` and not applied. Should I apply it?
2. **In a run, Undo would look usable when it isn't.** The table asks the fight's own `canTakeBack()`, which doesn't know the run allows no take-backs. Clicking it would only ask (`DebugFight.cpp` does the take-back); nothing on the table changes the fight. It needs whoever holds the fight (the run) to answer `canTakeBack()` and `takeBack()` through `FightScreen`.
3. **There's no palette in the repo, though both builders' briefs mention one.** I put mine in `src/screen/table/Palette.h`. I'd move it to `src/screen` at the merge so the run's screens share it rather than making a second one. That folder is yours.
4. **Escape with a pile open closes the whole game**, because `DebugFight` handles Escape before the screen sees it. For now a click anywhere closes the pile view.
5. **Some debug code is now unused:** `screen/debug/FightDraw.*`, `screen/debug/EnemyDraw.*`, and the debug fight's layout constants in `DebugDraw.h`. May I delete them?
6. **For `AGENTS.md` and `docs/`:** the table lives in `src/screen/table`, its timings in `Timings.h`, and the pictures harness in `out/ch17-table`. `tests.exe` still links nothing of SDL, because `FightScreen.cpp` takes its clock from `std::chrono::steady_clock`.
