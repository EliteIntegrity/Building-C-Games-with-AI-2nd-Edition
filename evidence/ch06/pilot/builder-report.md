# The Builder's Report, Chapter 6 (Pilot)

18 November 2026. A fresh Claude instance (Claude Opus 5.5, as a Claude Code subagent), given only the pilot's game with the contract its own AI had written committed as `35a2f42`, its standing orders, and the book's own Chapter 6 brief, `evidence\ch06\brief.md`, word for word and unchanged. The harness's counters at its hand-back stood at 50 tool uses, 260,608 tokens and 1,127,697 ms, about 19 minutes. What it said, word for word:

---

The Chapter 6 rules now work: all 23 tests pass (Chapter 5's 5 and Chapter 6's 18, 438 checks), the include check passes, and Debug and Release both build with no warnings. No header's public part changed, I didn't edit any test, and I didn't commit. You can now play the Pale Crawler fight from the brief.

**How to check it**, with the commands in `AGENTS.md`: build `windows-debug`, run `ctest --preset windows-debug`, then start `Wickdown.exe`.

**Playing it:**
- **Your hand:** the first turn draws the five Pick Swings and the second the five Braces. On the third, the discard pile becomes the draw pile and the Swings come round again. The Crawler can die on turn 3 at the earliest.
- **Attacking:** click a Pick Swing and it rises, and the Crawler gets a thick gold edge. Click the Crawler to play it there. Clicking the card again, or empty space, puts it back.
- **Brace** plays at a single click.
- **What's shown:** your health, Guard and Stamina, the Crawler's health and Guard, and the last 8 events. Cards you can't afford are dimmed.
- **Winning:** the heading changes to "You've won!" and the End Turn button becomes Start Again.
- The Crawler doesn't hit back yet; that's Chapter 7. So Brace's Guard just runs out at the start of your next turn.

**What I changed:**
- **Rules:** a new `src/rules/Card.cpp` (`needsTarget`). In `src/rules/Catalog.cpp`, `findCard` and the two cards. In `src/rules/Fight.cpp`, turns, drawing in order, the refill, playing cards, Guard, hits, winning and `describe()`. `Card.cpp` is added to the rules' `CMakeLists.txt`.
- **Game:** `src/game/DebugFight.h` and `.cpp` (the screen), a new `src/game/EventText.h` and `.cpp` (one sentence per kind of event), the deck in `src/game/main.cpp`, and the new files added to the game's `CMakeLists.txt`.
- **Runner:** I changed `src/runner/main.cpp`, though the brief didn't mention it. It only knew the names of 3 kinds of event and would have printed "Unknown" for most of them. It now names every kind, prints the card and the Guard a hit took, and uses the game's deck.
- **AGENTS.md:** a short note on starting the game unseen and silent. With those two settings SDL uses its software renderer, and the game ran that way here.

**Where the contract was silent, I chose these. Worth a look:**
- An effect's "times" repeats a Guard effect as well as damage.
- Nothing lands on a target already at 0 health. That covers Guard as well as hits.
- A hit that does nothing still makes a Damaged event, since the header doesn't list Damaged as "never for 0".
- A card can hurt the hero, but the hero never gets a Died event and can't lose. Losing is Chapter 7's.
- Ending the turn is allowed whatever the Choice's card and target fields hold, as the header says.
- `describe()` puts card and enemy ids in quotes, so even an id with spaces or `#` in it can't make two different states read the same.

**How I checked the screen:** I wrote a throwaway program, since deleted, in the ignored `out` folder. It made the game's own app, clicked through a whole fight with no window, and saved a picture after each step. I looked at the pictures, and identical ones confirmed that putting a card back, a press released somewhere else, and Start Again all leave the screen exactly as it was. I also ran the real `Wickdown.exe` unseen and silent for 3 seconds.

**Two notes:**
- `C:\LCPPBBG\WITH AI\pilot\src\game\DebugFight.cpp` is 461 lines, so Chapter 7's additions will push it past 500, and it will need splitting then.
- The Release build is now in `C:\LCPPBBG\WITH AI\pilot\out\build\windows-release\`.
