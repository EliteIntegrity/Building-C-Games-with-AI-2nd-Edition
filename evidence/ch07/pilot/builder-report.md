# The Builder's Report, Chapter 7 (Pilot)

18 November 2026. A fresh Claude instance (Claude Opus 5.5, as a Claude Code subagent), given only the pilot's game with the contract its own AI had written committed as `cc5c02e`, its standing orders, and the book's own Chapter 7 brief, `evidence\ch07\brief.md`, word for word and unchanged. The harness's counters at its hand-back stood at 105 tool uses, 380,170 tokens and 1,761,574 ms, about 29 minutes. What it said, word for word:

---

The job is done: every test passes, earlier chapters' included, in Debug and Release. The game is now a real fight against the Crawler, and the runner can replay a record and print its hash. Nothing is committed.

**Three things need your OK or attention:**
1. **`src/rules/Fight.h` changed.** It's a shared header. I added one private member, `shuffles_`, so later reshuffles remember the setup's `shuffleDeck`. The header's own comment invites private additions, but you asked to hear about shared headers. The public part is untouched.
2. **New header `src/rules/StarterFight.h`.** `starterFight(seed)` builds the starting deck against a Pale Crawler. The game and the runner both use it, so any record the game saves replays to the same fight in the runner. It isn't on the shared list in `docs/ARCHITECTURE.md`; the include check treats it as a rules-only header the programs may use. Say if you'd rather list it as shared.
3. **New file `tests/records/first_fight.hash`** (`a3e1d7c3cb4d6575`). The golden-record test asks for it to be saved once every other test passes. It's the same in Debug and Release.

**What changed**
- **Rules:** `Catalog.cpp` now has Trim the Wick, the Crawler's Bite/Bite/Hunker and `starterDeck()`. New files: `Enemy.cpp` (`findMove`), `FightSteps.h/.cpp` (the fight's steps, split out to keep `Fight.cpp` under 500 lines) and `Record.cpp` (record text and `replay()`). `Fight.cpp` now holds the View, the intentions, `describe()` and the hash.
- **Game:** draws only from the View. It shows the Light, such as "6 (Bright)", and the Crawler's next move as "Next: Attack 6" in the Bright, "Next: Attack" in the Dim and "Next: hidden" in the Dark. It shows the seed at the top right. When a fight ends, it saves `saves\<seed>.txt` next to `Wickdown.exe`, through a new `src/platform/Saves.cpp`, and the button becomes New Fight, which always picks a different seed. The drawing moved to `DebugDraw.cpp`, and long card names now wrap.
- **Runner:** `runner replay <record>` prints the hash as 16 hex digits. With no command it still ends three turns and prints every event, now in this fight with seed 7.
- **`AGENTS.md`:** a new "Records and Hashes" section. It covers the replay command, where saves go, and how to remake the hash file. Windows PowerShell's `>` writes UTF-16, which the tests can't read, so it shows a command that writes plain ASCII.

**Decisions the contract left open**
- If an enemy's move beats the hero, that enemy's place in its pattern doesn't move on.
- Stamina never goes below 0.
- The hash writes event kinds by name, so adding a new kind won't change old hashes.

**What I checked**
- **Tests:** 73/73 contract tests, the book's 12/12 and the include check pass in Debug and Release.
- **Golden record through the screen:** a throwaway program clicked through the golden record on the real screen code. It saved `saves\7.txt` identical to the golden record, and the runner replayed that file to the golden hash.
- **Screenshots:** I looked at Bright, Dim, Dark, won, lost, a card waiting for a target, and New Fight. They led to the card-name fix.
- **Real game:** started unseen and silent in both builds.
- **Clean-up:** I deleted the throwaway program afterwards.

**How to check it**
```powershell
cmake --build --preset windows-debug
ctest --preset windows-debug
.\out\build\windows-debug\runner.exe replay tests\records\first_fight.txt   # a3e1d7c3cb4d6575
.\out\build\windows-debug\Wickdown.exe
```
Play a fight to the end. Then replay its file the same way, e.g. `runner.exe replay out\build\windows-debug\saves\<seed>.txt`, and click New Fight.
