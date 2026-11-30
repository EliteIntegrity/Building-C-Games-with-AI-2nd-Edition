# The Contract Writer's Report, Chapter 16

20 November 2026. A fresh Claude instance (Claude Opus 5.5, as a Claude Code subagent), in the run's working copy, `pilot-run`, on the branch `run`, made at `1984869`, with its standing orders and their table of who owns what, and the brief in `contract-brief.md`, which it read from that file, word for word. The harness's counters at its hand-back stood at 211 tool uses, 821,603 tokens and 6,206,901 ms, about 103 minutes, a helper it started for the throwaway loader included. What it said, word for word:

---

I've written Chapter 16's contract on the `run` branch, nothing committed. Every preset builds and every check passes except the two test programs; the only failing tests are Chapter 16's own, plus three earlier tests I had to change. Before reporting, I ran the tests against a throwaway implementation, kept outside `src/` and since deleted. That check found one real bug in my tests, now fixed.

**Status, as AGENTS.md asks for a contract job**
- All three presets build. The 8 checks pass in each, the include, length, contract and whole-numbers checks among them.
- `book_tests.exe` passes in full.
- `tests.exe` runs 517 cases, and 121 fail:
  - 118 are Chapter 16's own, out of 122. Four already pass, because the stand-ins happen to satisfy them: the default run numbers, the choice and event numbers, and records today's code already refuses.
  - 3 are earlier tests I changed to check what Chapter 16 adds: "A card is an attack, a skill or gear, with one of five rarities", "loadFolder() names each file it can't read" (now six files), and "The loader reports every problem…" (the new rarity words).
- The AddressSanitizer build reports no memory errors.
- **Throwaway check:** I wrote the run code and a helper agent wrote the loader, both from the headers and DATA.md, in a git-ignored scratch copy. Everything passed except `tests/engine/DesignCardTests.cpp`, whose card count the builder must raise by three when the mended forms arrive.
  - It caught one real bug: the test catalog would have picked up the real data's encounters and discoveries once those files exist.
  - It also settled four loose loader rules in DATA.md.
  - I deleted the scratch copy so the builder doesn't find a finished implementation.

**What I wrote**
- **New shared headers in `src/rules`:**
  - `Map.h`: the constants, `PlaceKind`, `Zone`, `Place`, `Map`, `PlaceWeights`, `zoneOf()`, `placeSeed()` and `makeMap()`.
  - `Run.h`: `RunPhase`, `RunSetup`, `RunState`, `RunView` and `Run`, with `checkRunSetup()`, `newRun()` and `replay()`.
  - `Outcome.h`: the outcome types, options, discoveries and encounters.
  - `Tuning.h`: `RunTuning`.
- **Changed shared headers:**
  - `Card.h`: `Rarity::Mended`, and `CardDef::mended`.
  - `Catalog.h`: encounters, discoveries and their finders.
  - `Choice.h`: 11 run choices added at the end, with `NO_CARD`.
  - `Event.h`: 13 run events added at the end.
  - `Record.h`: a run's record. Its first line is `run`, then `version 2`, `data <16 hex digits>` and `seed`. `replay()` for a fight refuses a run's record.
  - `Trigger.h`: a comment only.
- **`docs/DATA.md`:** the six files, mended cards, the run's numbers in `tuning.json`, `encounters.json`, and `discoveries.json` with its options and outcomes. Every new problem has its exact words and order.
- **Loader interface:** `src/content/Load.h` gives `content::Tuning` a `run` member, and `loadText()` gains two optional texts.
- **Stand-ins so the tests link:** `Map.cpp`, `Run.cpp`, two finders in `Catalog.cpp`, and `loadText()` in `Load.cpp`. They do nothing; the builder replaces them.
- **Tests:** 25 new files in `tests/contracts` (122 cases), covering everything the brief listed. I added a soak test of 60 random runs, which must end, add up and replay to their hashes.
- **Earlier tests changed:** the Chapter 8 and 11 file, card and fingerprint tests, for the six files, the rarity words and the new texts in fingerprint comparisons.
- **Files outside the run builder's row:** `tests/contracts`, `docs/DATA.md`, `tests/SharedHeaders.cmake` and `tests/contracts.sha256` (rewritten, 110 files) are yours in the table. A contract can't be written without them, as the earlier contract commits did, but that's your OK to give.

**What I chose that the brief didn't say**
- **Map:**
  - The boss is its own place below level 12, in the middle column.
  - The second passage starts in a different column, so level 1 always offers a choice.
  - Level 11 can't be a camp, since it leads to the camps.
  - A place no weighted kind may fill becomes a fight.
  - Caches have a weight, 0 by default, so they appear only on level 6.
  - Encounters are picked when the map is made, kept on each place, and hidden from the View.
- **Placeholder numbers:**
  - Silver: 50 to start, 15 after a fight, 30 after a hard fight.
  - Prices: cards 45, 70 and 110 by rarity, finds 120, and 60 to leave a card behind.
  - Weights: places 45/12/22/9/12/0 (fight, hard fight, discovery, trader, camp, cache); card rarities 60/30/10 (common, uncommon, rare).
- **Random streams:** each place has its own seed. Rewards, the trader and caches draw from its rewards stream, and discoveries from its discoveries stream. The exact draws are written down, so tests can recompute an offer.
- **Choices:** mending at a camp and leaving a card behind at a trader take the card in the same choice, like a card waiting for its target. Choosing among offered cards is a phase of its own.
- **Discoveries:**
  - Each has two or three options, and an option's text is checked against its outcomes' amounts.
  - An option has at most one card-of-your-choice outcome and one offer.
  - Every discovery has an option that can always be taken.
  - A discovery the run hasn't met comes first.
  - Losing health can end the run.
  - A deck never drops below one card.
- **During a fight:** the run keeps the health it started the fight with. A broken find stays broken and is left out of later fights. The deck and the Light reset after each fight. `fight()` still returns the last fight after it ends.
- **Additions beyond the brief's names:** `Run::record()`, `Run::hash()`, and a `RunSetup` that can start at a place, take a test's own map, or not shuffle. `RULES_VERSION` stays 2, so the golden records keep their hashes.

**What I left for the builder**
- All the code behind the headers, replacing the stand-ins.
- `data/encounters.json`, `data/discoveries.json`, and the starting cards' mended forms. The real-data tests need every zone's fight and hard fight, a boss, and mended forms of the same kind.
- The `DesignCardTests` card count.
- The run's screens, saving after every choice, loading, and the runner's run commands.

**What the contract should settle but couldn't**
1. **Mended forms for every card:** the brief says each card names one. I made `mended` optional, because on this branch only the starting three can have theirs; the table gives the other cards to the content builder. A rule that every card has one can be added at the merge.
2. **The bot:** the brief puts `RunView` in `Run.h`, a front, which the bot may not include. Chapter 26 needs that rule or the file changed.
3. **Arriving at a place:** the design lists it as a moment, but a run has nothing for it to do yet, so it still never comes.
4. **No golden run record yet:** `tests/records` and the runner check are yours. The save file's name and place aren't in the contract either.
5. **Waiting on you at the merge:** in `AGENTS.md`, the run's record format and the header kinds. In `DECISIONS.md`, the choices above. In `ARCHITECTURE.md`, where `RunView` lives and the new data files.

**How to check it:** in a PowerShell with the x64 build tools started, run the loop of commands in AGENTS.md's contract-job rule. The checks should all pass in every preset, `book_tests.exe` should pass, and `tests.exe` should show the 121 failures above.
