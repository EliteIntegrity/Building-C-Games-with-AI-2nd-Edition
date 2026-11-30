# The Builder's Report, Chapter 11

A fresh Claude instance (Claude Opus 5.5, as a Claude Code subagent), given only the game's folder on `main`, the standing orders, the documents they point to, and the brief, on 11 November 2026. When it finished, its counters stood at 53 minutes, 292 tool uses and about 650,000 tokens. Its report, word for word:

---

I've done all of the brief, and every test passes, the earlier ones included. Nothing is committed. I didn't change any contract, shared header, doc or golden record.

**What I made or changed**
- **Data:** `data/finds.json` holds the design's eight finds. `data/cards.json` has the twelve new cards from Heavy Hammer to Night Eyes, and the Drip Bat now gains 2 Might when another bat dies.
- **Rules:**
  - Each status's rule is one line in `Statuses.cpp`.
  - Each perk's rule is in `Perks.cpp`.
  - `Moments.cpp` says whose triggers each moment wakes, and each moment is set off from one place in the code.
  - The fight's text dump only writes the new things (statuses, finds and so on) when a fight has them, so the golden record still gives its old hash.
- **Loader:** it reads `finds.json` and every new field, with the checks `docs/DATA.md` asks for.
- **Saves:** each save now gets a `.setup` file beside it, saying the deck, enemies, finds, health and Light it began with. The runner replays a save from that file. Saves without one, including the golden record, replay as before.
- **Screen:** the start screen lets you choose the enemies, the deck (starting deck or one of every card) and a find or none. In a fight you see your statuses, each enemy's statuses, your Gear in play, your finds and the cards used up.
- **Tests:** `Chapter11Tests.cpp` wasn't in `tests/CMakeLists.txt`, so it never ran; I added it. The four new headers are in the include check's vocabulary list. I added my own engine and loader tests and a runner check for the setup files. I updated `AGENTS.md`.

**How I built and checked it**
- Debug and Release both build with no warnings, and CTest passes all 6 checks in each. That's 174 test cases, including the 40 contract tests.
- I played fights in the game and saved screenshots to `C:\LCPPBBG\WITH AI\game\out\shots\chapter-11`.
- I replayed a real save (two bats, one of every card, Glowstone) with the runner, and it gave the same hash the game saved.

**Choices I made without being told**
1. **Where the setup lives:** I didn't change the record format. The setup's text is in a new header, `rules/SetupText.h`, used by both the game and the runner but not on your shared list. If you'd rather it went into the record itself, as planned for Chapter 16, that needs your OK.
2. **Order of things:** on turn 1, start-of-fight effects come before start-of-turn ones. At a turn's end, end-of-turn effects come first, then your Bleed, Shaken and Exposed tick down, then the enemies move.
3. **Endless loops:** a find, Gear card or enemy can't set itself off again while it's still acting.
4. **After a win:** once the last enemy dies, only end-of-fight effects (like Water Flask) still happen. So a future "whenever an enemy dies" find wouldn't count the last one.
5. **Lucky Carabiner:** it also saves you from dying to Bleed, and never leaves you with more health than you had before the blow.
6. **Find messages:** "Glowstone takes effect" only appears when the find actually does something, not at every change in the Light.
7. **Intentions show the move's own number:** a frenzied Drip Bat shows "Attack 3" but hits for 5. Its Might 2 shows in its box. Is that what you want?
8. **Footing:** it adds to every Guard gained, as `Status.h` says, not only Guard from cards as the design table says.
9. **The loader:** it refuses "chosen" as the target of any trigger effect, not just damage. It allows "hero" in a find's or Gear's trigger.
10. **Dead enemies:** an enemy that dies partway through its own move now stops there.
11. **Rarities:** the design gives none for the new cards, so I chose them:

| Rarity | Cards |
|---|---|
| Common | Heavy Hammer, Thrown Rock, Chisel Strike, Rope Line, Lamp Oil, Chalk the Wall |
| Uncommon | Blind Swing, Rockfall, Douse, Belay Rig |
| Rare | Flare, Night Eyes |

12. **Long lines:** Night Eyes' text makes one 93-character line in `cards.json`, because a JSON string can't be split. Your `Chapter11Tests.cpp` is 720 lines, over the 500-line rule; I left it alone because it's a contract.

To check it, run `cmake --build --preset windows-debug` and `ctest --preset windows-debug` in the developer shell. Then play a fight in `Wickdown.exe` and run `runner.exe replay <saves folder>\bats-<seed>.txt`: the number it prints should match the `.hash` file beside the save.
