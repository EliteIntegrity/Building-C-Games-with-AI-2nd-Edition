# The Contract Writer's Report, Chapter 11

19 November 2026. A fresh Claude instance (Claude Opus 5.5, as a Claude Code subagent), given the book's game as Chapter 10 left it (`67b5d03`), its standing orders, and the brief in `contract-brief.md`, which it read from that file, word for word. It was cut off once by the usage limit, partway through, and resumed after the reset with a one-line message to carry on. The harness's counters at its hand-back stood at 124 tool uses, 847,946 tokens and 2,380,219 ms, about 40 minutes of work. What it said, word for word:

---

I've written the Chapter 11 contract: headers only, the updated `docs/DATA.md` and data files, and 101 new test cases. Nothing is committed. The code compiles with `/W4 /WX`, and the game and the runner still link. `tests.exe` and `book_tests.exe` won't link until a builder writes four functions: the two `StatusPoints::operator[]`, `Catalog::findFind()` and the four-file `loadText()`. Every earlier contract was in the same state.

To check my expected numbers, I wrote a throwaway implementation in a scratch copy under the ignored `out/` folder, then deleted it. Against it, all 230 test cases passed, along with the book's tests, the include check and the runner check, in Debug and Release, with the golden hash unchanged. I then broke the rules on purpose 36 ways. The tests caught 35, and the 36th changed nothing you could observe.

## What I wrote
- **Shared headers:**
  - New `Status.h`, `Trigger.h`, `Perk.h` and `Find.h`, with the brief's names. `Find.h` also has `Find`, a find in a fight, with a `broken` flag.
  - `Effect.h`, `Card.h`, `Enemy.h`, `Catalog.h`, `Event.h` and `View.h` gain the brief's fields and values, always at the end.
  - `Fight.h` holds the whole timing, every number's formula and when a fight is won or lost.
  - `Record.h`: `RULES_VERSION` is now 2. `content/Load.h` reads `finds.json`.
- **Data:** `finds.json` has the eight finds, and the Drip Bat has its frenzy trigger. `tuning.json` didn't need anything new.
- **Tests:** ten `Chapter11*Tests.cpp` files plus helpers. The events-add-up check now also follows statuses, the used-up pile, Gear in play, added cards' numbers and broken finds. It moved to `EventCheck.cpp` to keep `TestHelpers.cpp` under 500 lines.
- **Also changed:** the CMake lists, the include check's list of shared headers, and one word in `ARCHITECTURE.md`.

## Earlier tests I had to change
"Earlier tests must still pass" can't fully hold alongside the brief's own features, so I made the smallest changes these features force:
- **Golden records:** the Dark's extra damage changes how old fights replay, so by `Record.h`'s own rule `RULES_VERSION` went to 2. Only the `version` line changed in both golden records; the choices and hashes are the same. I edited the book's record instead of deleting and remaking it, so its hash is still checked.
- **"Two Drip Bats fight at once":** with the frenzy, the surviving bat's Swoop shows and deals 5 (health 43, not 44).
- **Chapter 8's exact words:** the card kinds now include gear, and the effect words include heal. The test's wrong examples became `"potion"` and `"punch"`.
- **`finds.json`:** a missing folder now lists four files, and three fingerprint comparisons also pass `finds.json`.

## Choices the brief didn't make
- **Turn order:**
  - The hero's Guard is lost only from the second turn on, so Old Helmet's Guard lasts the first turn. No earlier test can tell the difference.
  - FightStart comes after the deck's shuffle. TurnStart comes once the cards are drawn.
  - TurnEnd comes after the hero's statuses tick, so a status given then lasts the next turn.
  - CardPlayed comes before the card goes to its pile, so Gear doesn't see its own play.
  - Enemies' statuses tick after every enemy has moved.
  - FightEnd only comes on a win, just before FightWon.
- **Triggers:**
  - Order: finds, then Gear in the order it was played, then living enemies from left to right.
  - A moment inside another is handled at once, and a trigger never acts while it's already acting, so every choice ends.
- **Numbers:**
  - Every hit uses the damage formula, whatever makes it, so Might counts even on Backfire's hit on yourself.
  - Footing counts for whoever gives the Guard, each time a Guard effect lands, from any source.
  - Shaken and Exposed are a flat 2 whatever their points.
  - An intention's number counts the enemy's Might and Shaken and the hero's Exposed, as things stand now.
- **Conditions** are checked once, as the effect starts.
- **Lucky Carabiner** saves you from a hit or a Bleed.
- **The win** comes at the end of the step the last enemy died in. A loss stops everything at once.

## Left for the builder
- All the code: the fight rules, the loader and the fingerprint.
- `describe()` and `hash()` must leave a fight without Chapter 11's things exactly as before, so the golden hash holds.
- The game's event text has no wording for the new events.
- The game's fights still start with no finds and no Gear in the deck.

## What the contract couldn't settle
1. **Glowstone:** the design says "drops to 3", but LightChanged can't tell a drop from a rise. As written, it also acts when Trim the Wick lifts the Light from 2 to 3, and a test pins that. Fixing it needs a direction on the moment, or the text changed to "changes to 3".
2. **Frenzy:** it's written as "another enemy dies". With only bats that matches the design, but once Chapter 18 mixes bats with other enemies, any death will frenzy them.
3. No event says a Gear card or an enemy's trigger acted, only `FindWoke` for finds. Bleed's health loss is a plain `Damaged` event.
4. An intention has no hit count, so "3 damage twice" shows 3.
5. A record doesn't hold the hero's finds. I've left that to Chapter 16's run record.
6. `place_entered` is refused in the data until the map arrives in Chapter 16. `map_sight` loads, for the Brass Compass, but does nothing yet.
7. The Brass Compass's text says "2", not the design's "two", because the text check needs digits.

To check it: read the `Fight.h` class comment, the "Chapter 11" parts of `docs/DATA.md` and `git diff`. `ctest --preset windows-debug` will pass once the code is written.

## A Note on the Counters

Added 20 November 2026 by the lead. The counters above cover only the contract writer's second sitting, after the 5-hour usage limit stopped it. Its first sitting ran from 12:41:39 to 13:28:05 with 93 tool uses, so the whole job took about 86 minutes and 217 tool uses. Its 847,946 tokens are right as given.
