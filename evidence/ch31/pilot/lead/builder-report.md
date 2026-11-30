# The Builder's Report, Chapter 31

30 November 2026, 03:25. The fresh builder, from `builder-brief.md`, in `C:\LCPPBBG\WITH AI\pilot-supplies-pack`, on `supplies-pack`. It worked while the reviewer read the contract. The lead read the report, looked at its two pictures, read how the run takes a played supply out of the pack (by the card's number, as the contract says), committed its work as `c2a4a3a` and merged it into `supplies` as `7e7685d`. The harness's counters: 199 tool uses, 4,796,983 ms (about 80 minutes) and 443,816 tokens. What it said, word for word:

---

I've built the supplies behind your contract in `C:\LCPPBBG\WITH AI\pilot-supplies-pack` on `supplies-pack`, and `.\check.ps1` passes on every preset. All 17 Chapter 31 cases pass, the golden records and batch are unchanged, `RULES_VERSION` is still 4, and no contract file was touched. Nothing is committed.

## What `.\check.ps1` said
The final run passed: windows-debug, windows-release and windows-asan each 16 of 16, web 20 of 20 in Node, and the browser check in Edge.

The run before it failed, and only in the browser check. That check clicked Take None at its old spot, which my new layout moved. I changed its click in `tests/BrowserPlay.mjs` (not a contract file) to Take None's new middle, ran the browser check alone (passed), then re-ran the whole command.

## What I built
- **The rules:**
  - A run starts with its setup's pack, and packing a Used-up card at an offer is the choice `pack 1`.
  - A fight's supplies come into the hand as it starts and stay there as the turn ends.
  - When a fight ends, won or lost, each supply that was played leaves the pack.
  - A run that packs nothing is described and hashed exactly as before.
- **The words** in `src/words/Supplies.cpp`, worded as the contract gives them.
- **The reward screen:**
  - A Pack button under each card that can be packed, lit when the pointer is on it.
  - The pack's line, two Small lines in a frame like the fight's end box.
  - To make room for five cards, each card is 16 units shorter (264 instead of 280); only the picture shrinks.
  - Take None and the line about why taking none can be right now share one row below the frame, with Take None on the right. Everything ends above the strip where a failed save is reported.
- **Elsewhere:**
  - The map shows "Flare goes in your pack."
  - A card packed plays the card-gained cue.
  - On the card table, a supply has a "Supply" tag in the lamp's colour under its cost badge, which shows even in a crowded hand. It's turned with the card, and stays on it when the card rises or is picked up.
  - The runner's show says what the pack holds, each card packed, and marks a supply in the hand.

## How I proved it
- **Contract cases:** before my code, the 17 Chapter 31 cases failed. After it, all 945 cases in `tests.exe` passed. The book's tests were unchanged: 197 pass, and the same 18 marked assertions fail as expected.
- **My own tests:** I wrote these three alongside the code rather than seeing them fail first; they all pass.
  - `tests/screen/table/SupplyTableTests.cpp`: the card table's Debug check holds for a fight with supplies, choice by choice, whether watched or skipped. It catches a supply discarded at the turn's end, and a played supply whose used-up step never plays out. The mark stays on a supply when it rises or is picked up.
  - `tests/screen/run/PackScreenTests.cpp`: at an offer of five Used-up cards nothing overlaps and everything is on screen. Each Pack button lights when pointed at and packs its own card. The pack's line stays inside its frame whatever the pack holds.
  - `tests/engine/SupplySoakTests.cpp`: random runs with packing among the choices, explained below.
- **Chapter 16's soak never packs.** Its list of candidate choices has no `packCard`. In a trial it met 103 offers with a card it could pack, packed nothing in its 60 runs, and so played no supplies. My `SupplySoakTests.cpp` is the same soak with packing added: 19 of 60 runs pack (22 cards in all) and play 21 supplies, and every run ends, adds up and replays to its hash.

## The two pictures
Drawn on the real canvas, unseen, at 2560 by 1440:
- `<scratchpad>\ch31\pictures\reward_pack.png`: seed 1's first offer with a Used-up card, Catch Your Breath, with Pack under it, the framed line "Your pack is empty. It holds 2. …", and Take None on the right.
- `<scratchpad>\ch31\pictures\table_supply.png`: a run's first fight with the tagged supply Lamp Oil beside a Lamp Oil drawn from the deck.

The throwaway program that drew them is in the scratchpad's `ch31\build\pics`.

I updated `docs/HANDOFF.md`, `docs/ARCHITECTURE.md` (the soak row) and `docs/DECISIONS.md` (a new last entry), and the docs check rewrote the map.

## Decisions for you
1. **Should Chapter 16's soak pack?** Adding `Choice::packCard(place)` to its candidates in `tests/contracts/Chapter16SoakTests.cpp` would make it pack. That's a contract change, so it's yours. I'd say yes; my twin soak shows it would pass.
2. **Is the new reward layout acceptable?** Cards 16 units shorter, and Take None moved from the middle to the right. I found no other way to fit five cards, the Pack buttons, the pack's line and Take None above the failed-save strip.
3. **The test paragraph in `docs/WORDS.md` is now out of date.** It still says the supplies' words are stand-ins. It's a contract file, so I left it.
