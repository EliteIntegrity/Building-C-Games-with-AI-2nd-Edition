# The Follow-Up to the Builder, Chapter 7 (Pilot)

18 November 2026. Sent to the same builder after the lead's review of its first report, `builder-report.md`. The harness's counters for the follow-up: 22 tool uses, and about 2 minutes. The builder's whole session came to 400,313 tokens.

## The Follow-Up, Word for Word

Thanks, this is good work. Yes to the private member in `Fight.h`, and leave `StarterFight.h` off the shared list, as your own header. Keep `tests/records/first_fight.hash`: I'll commit it with your work.

One thing to change before I commit. The game shows the fight's seed at the top right while the fight is on. The View sorts the draw pile so that its order stays a secret, but the seed gives the order away. Anyone who can run the rules, as anyone with this code can, could deal the deck from the seed and know every card to come. Take the seed off the screen until the fight is over. Then the end screen's line saying where the record is saved names it, which is enough to find the fight again.

Keep every test passing, and tell me what you changed.

## Its Report, Word for Word

The seed no longer appears on screen while a fight is on. The first place it shows is the end screen's line naming the saved record, such as "The fight's record is saved as saves/7.txt". All tests still pass, in Debug and Release.

**What I changed** (all in `src/game`):
- **`DebugDraw.cpp` and `DebugDraw.h`:** `drawHeading()` no longer takes or draws the seed; it draws only the turn, or how the fight ended. Its comment explains why: with the seed, anyone could deal the deck and learn the draw pile's order.
- **`DebugFight.cpp`:** `draw()` no longer passes the seed. I also changed the note shown when saving fails, which you didn't ask for. It now says "Couldn't save the fight's record as saves/<seed>.txt", so the end screen names the seed whether or not the save worked.
- **`DebugFight.h`:** the class comment now says the end screen's line is the first thing to show the seed. The `<cstdint>` include moved from this header to `DebugFight.cpp`, which is the only file that uses it.

**Checked**
- Both presets build with no warnings, and `ctest` passes in each: the 73 contract tests, the book's 12 and the include check.
- The golden record still replays to `a3e1d7c3cb4d6575`, since only drawing changed.
- With the throwaway screen check, briefly rebuilt and then deleted again, the turn-1 picture shows no seed. The end-screen picture shows the saved-record line, and `saves\7.txt` still matches the golden record exactly.
- The real game starts and runs unseen and silent.

As you agreed, the private member in `Fight.h`, `StarterFight.h` as my own header, and `tests/records/first_fight.hash` stay as they are. Nothing is committed.
