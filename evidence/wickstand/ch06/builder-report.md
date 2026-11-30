# Wickstand's Builder, Chapter 6

19 November 2026. A fresh Claude instance (Claude Opus 5.5, as a Claude Code subagent), given Wickstand's folder with the contract committed as `23b4b86`, its standing orders, and the brief in `brief.md`, which it read from that file, word for word. The harness's counters at its hand-back stood at 138 tool uses, 512,739 tokens and 2,226,695 ms, about 37 minutes. What it said, word for word:

---

The slice is done and playable. The contract's 17 functions now have code behind them, the flow has its cards, and the look draws a plain picture of circles and rings. All 148 tests pass in both presets (138 old, 10 new), and both build with no warnings. Nothing is committed.

## What changed

**Rules.** No rules header changed.
- One new `.cpp` per system: `caver.cpp`, `pick.cpp` (with Hot Wick), `lamp.cpp`, `crawlers.cpp`, `spawning.cpp`, `loot.cpp` (sparks and levels), `upgrades.cpp`, and `step.cpp` for the order of a step of play.
- A new internal header, `measures.h`, holds what the systems share.
- `run.cpp` now runs the stages, the offer and the choice, and its fingerprint covers the whole world.
- `record.cpp` writes and reads `choose N` lines.
- To check "the same run on every build", I compared two long runs: debug and release gave the same fingerprints.

**Flow.**
- The cards take 1/2/3, the arrows (or A/D) then Enter or Space, a pointer over a card, and a click.
- They ignore presses for 0.4 s, and again after each new offer.
- While the cards are up, the run is held and the time passing is thrown away, so nothing races to catch up afterwards.
- The flow now hands each frame's events to the look. Without that, the run's event list grew without limit.
- The card positions are in `layout.h`, shared by drawing and clicking.

**Look.** It draws what you asked for: the caver, the crawlers, the sparks, the lamp's reach as a ring, and health, level and time along the top. The cards show their key, name, sentence, a pip per level and "New".

I added five small things so it reads in play:
- faint floor dots, so walking shows;
- a slightly lighter disc inside the light;
- dark rims round crawlers, so a crowd shows its members;
- the pick's arc when it swings;
- the caver blinking white while it can't be hurt.

The upgrade names and card sentences are in `words.h`, and I wrote the sentences, so they're worth a read. Quick Hands uses the design's own example, "15% more often", though ×0.85 of the time works out to about 18%.

**App:** the mouse becomes the flow's pointer.
**Docs:** the folder table in `ARCHITECTURE.md`, and one testing note in `AGENTS.md`.

## How to check
In PowerShell, after `Enter-VsDevShell`: `cmake --build --preset windows-debug`, then `ctest --preset windows-debug`. The same works with `windows-release`. I also ran each build's game unseen and silent for 4 seconds, and both closed cleanly.

## How to play
Run `C:\LCPPBBG\WITH AI\wickstand\out\build\windows-release\Wickstand.exe`, or press F5 in Visual Studio.

- Any key lights the lamp, and WASD or the arrow keys walk. The pick swings by itself.
- Sparks within 30 pixels fly to you. When the gold bar fills, the run holds for three cards.
- Crawlers hurry through the dark and creep inside the ring, and the ring shrinks over the ten minutes. Last to 10:00 to win.
- F11 or Alt+Enter fills the screen.
- **Esc quits straight away.** There's no pause, results screen or restart yet, so start the game again for a new run.

Bats, rings, walls and stalagmites, glowcaps, sound and the gamepad are not in yet. In quick test runs, a caver standing still fell at 1:05 to 1:49, and one walking in circles lasted 2:25 to 3:47; balance is a later job.

A small "press Enter to go again" after a run ends would make it easier to play several runs. Want me to add it?

New files are in `C:\LCPPBBG\WITH AI\wickstand\src\rules\`. The other changes are in `C:\LCPPBBG\WITH AI\wickstand\src\flow\`, `C:\LCPPBBG\WITH AI\wickstand\src\look\`, `C:\LCPPBBG\WITH AI\wickstand\src\app\main.cpp` and `C:\LCPPBBG\WITH AI\wickstand\tests\flow_tests.cpp`.
