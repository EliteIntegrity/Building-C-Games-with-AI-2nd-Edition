# The Builder's Report, Chapter 21

26 November 2026. A fresh builder, from `brief.md`, on `pilot`. The harness's counters: 159 tool uses, about 41 minutes and 398,030 tokens. What it said, word for word:

---

I've done everything the brief asks for, but `.\check.ps1` fails, on one contract test that no code can make pass. The test is in `tests/contracts/Chapter21ListTests.cpp`, "A picture is found by its whole name, and only by that". At line 208 it checks `found == &picture`. In `src/screen/Pictures.h`, `PICTURES` is a plain `constexpr` array at namespace scope, so each C++ file gets its own copy. `findPicture()` therefore can't return the address of the copy the test is looking at. The fix is one word in the header: `inline constexpr std::array<...> PICTURES`, then rewriting `tests/contracts.sha256`. That's a contract change, so I left it for your OK and didn't touch the contract or the hash list.

**What `.\check.ps1` said:** "check.ps1 FAILED: the windows-debug preset failed, as shown above, and nothing after it was run." In windows-debug, `tests.exe` ran 629 cases, 628 passed, and only that one failed. The other 10 CTest checks passed, `pictures` and `contracts` among them. Because `check.ps1` stopped there, I built windows-release and windows-asan by hand. In both, every CTest check but `tests` passed, and `tests.exe` with only that case left out passed 628 of 628, with no AddressSanitizer errors.

**The pictures** are in `C:\LCPPBBG\WITH AI\pilot\out\ch21\shots\pictures`. They come from a run from seed 21, played with no window and no sound, choosing with the rules alone. Fights I didn't photograph were finished with the dev screen's commands.
- `title.png` and `reward.png`.
- `upper_*`, `middle_*`, `deep_*` and `boss_*`: each fight's start, the caver's blow crossing and landing, an enemy's blow crossing back, the next turn, and the win.
- `deep_6_dim.png` and `deep_7_dark.png`: the table readable at Light 1 and Light 0.

The program that makes them is `out\ch21\shots`, and `AGENTS.md` now says how to rebuild it.

**What I built:**
- **`Pictures.cpp`:** finds a picture by its whole name, and names each card's, enemy's and cave's picture. A mended card shows the picture of the first card, by id, whose mended form it is.
- **The real canvas:** `SdlPictures.cpp` now fits each picture with `fittedBox()`, so nothing is stretched. Its new harness test, in `CanvasDrawTests.cpp`, draws a square picture into wide, tall and odd boxes and checks the pixels against the recording canvas. It also checks that a real enemy painting stands on its box's floor.
- **The card table:**
  - The fight's cave fills the screen: the zone's, or the boss's, which the game sets every frame. Practice fights show the upper caves'.
  - The caver stands at the left, in a 2:3 box on the floor the art orders paint, 452 down.
  - The enemies are in the right two-thirds. Each has its panel on top and its figure below, in a square box standing on the floor.
  - Arriving enemies drop in from above the screen, and falling ones shrink into the floor.
- **The cards:** each card's picture is on top, 140 by 105 in the hand. The cost sits over its top-left corner, the kind over the top-right, and the name on a banner across its foot, as the art orders' frames left room for. The reward and trader cards show their pictures the same way.
- **The blows:** every hit whose attacker isn't its target crosses the table as a streak, gold for the caver's and red for an enemy's. The attacker lunges after it, and it lands as the hit's beat starts. It plays in the time before that beat, so no beat's timing or test changed. A Bleed doesn't cross.
- **The Light:** the lamp darkens only the cave, the caver and the enemies. Every number, word, panel and card is drawn after the lamplight.
- **The title:** its painting fills the screen, with a small panel behind the volumes, which sit over bright rock.
- **Tests:** a new `tests/screen/table/TablePictureTests.cpp` has three cases: the cave, caver and enemies' boxes and drawing order; every card's picture box at its shape; and blows crossing each way.
- **Notes:** I added notes to `AGENTS.md`. I didn't touch the out-of-date "Who Owns What" section.

**What I chose:**
- **Enemy sizes:** a figure grows with its most health, from 70% of its room at none to all of it at 30 or more. A Drip Bat is small, and the bosses fill their space.
- **The kind tag:** it shows only Attack, Skill or Gear. Every Kept or Used up card already says so in its text, and the full line wouldn't fit as a tag.
- **Cards aren't darkened:** card pictures stay bright as the Light falls, because the art order says cards are never darkened. I read "the paintings" in the brief as the caver and the enemies.
- **The enemies' move:** they now lean toward the caver as they move, instead of dipping down.
- **The buttons:** End Turn and Undo moved 8 units down, so they sit below the floor.

**Decisions for you:**
1. Add `inline` to `PICTURES` in `Pictures.h` and rewrite the hash list. I recommend yes; it's the only thing between this work and a passing `check.ps1`.
2. Should the run's other screens (map, camp, trader and the rest) show the zone's cave behind them? I left their plain backdrop.
3. `docs/DECISIONS.md` says the title plays at full Light "until Chapter 21 lights its lamp layer by layer". I didn't build that; tell me if this chapter should.

Nothing is staged or committed, and I made no changes in `pilot-run`, `pilot-table`, `pilot-content` or `C:\_tools`.
