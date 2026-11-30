# Wickstand's Chamber Contract, Chapter 7

19 November 2026. A fresh Claude instance (Claude Opus 5.5, as a Claude Code subagent), given Wickstand's folder with the playable slice committed (`bf16db2`), its standing orders, and the brief in `contract-brief.md`, which it read from that file, word for word. The harness's counters at its hand-back stood at 189 tool uses, 594,412 tokens and 3,365,232 ms, about 56 minutes. What it said, word for word:

---

I've written the chamber's contract and left it uncommitted. The test objects and the game build, and the borders check passes. The tests won't link until the builder writes three functions: `wallReach`, `layChamber` and `takeOil`.

To check the tests themselves, I built a throwaway implementation of the contract in the git-ignored `out` folder, then deleted it so the builder starts from the contract alone. Against it, all 184 other test cases passed, including every earlier one, and the golden test failed only because no fingerprints are saved yet. I also planted about 25 faults one at a time, such as a caver that stops dead at rock instead of sliding, crawlers that never turn aside, or a fingerprint that leaves out the wall. The tests caught every one.

**What I wrote**
- **`src/rules/world.h`:** `Chamber`, holding `wall`, `stalagmites` and `lostCavers`, all plain structs that can be compared. `World` gains `chamber`. The wall is stored as its distance from the middle at each of 360 degrees, blended between degrees, and `wallReach` reads it so the look can draw what the rules collide with.
- **`src/rules/events.h`:** `OilTaken`, which reports where the lost caver lies and which of the two it was.
- **`src/rules/tuning.h`:** the chamber's numbers, each beside the design's words, plus the oil's two numbers.
- **`src/rules/systems.h`:**
  - what "inside a stalagmite" and "inside the wall" mean;
  - `layChamber`, with its draw order;
  - the oil system `takeOil`, and where it runs in a step;
  - how walking, crowding, biting and coming out of the dark keep clear of rock.
- **`src/rules/run.h` and `record.h`:** the run lays out its chamber from the layout stream, its fingerprint includes the chamber, and the game version goes to 0.3.0.
- **Tests:** `tests/rules_chamber_tests.cpp`, `tests/rules_oil_tests.cpp`, `tests/rules_golden_tests.cpp` and new helpers in `tests/rules_worlds.h`. The tests measure the rock in their own way, never with the rules' code.
- **Five golden runs** in `tests/records`: `wait_on_the_title`, `walk_in_circles`, `walk_along_the_wall`, `stand_still` and `wander`. A run with no `.fingerprint` file fails and prints the 16 hex digits to save and the full path to save them in, once every other test passes.
- **Docs:** I added notes to `AGENTS.md`, and corrected the stored-records paragraph and work-plan step 3 in `docs/ARCHITECTURE.md`.

**What I chose that the brief didn't say**
- "Inside the wall" is measured along the line out from the chamber's middle, not to the wall's nearest point. Where the wall is steep, a body can overlap it by under a pixel.
- A world built by hand in tests starts in a plain round chamber, 1,050 pixels out, with nothing in it. That keeps every earlier test valid.
- The layout follows the prototype's method, with its numbers in `tuning.h`:
  - the wall's waves;
  - stalagmite sizes in two bands, 18% big;
  - gaps of 56 pixels between stalagmites and 36 to the wall, so the caver can always walk between them;
  - 24 pixels of open floor around each lost caver.
- The oil is taken within 24 pixels, measured between the two middles, and only during play.
- Crawlers also turn aside around stalagmites while fleeing after a win.
- A crawler wedged between the caver and a stalagmite ends up overlapping the caver, never inside the rock.
- A crawler that finds no clear spot to come out at is dropped. The prototype instead fell back to a spot toward the middle.
- Sparks are not kept out of rock.
- Each golden run has one fingerprint, taken at its end. That shows two runs parted, but not when.

**What I left for the builder**
- All the code, and saving the five fingerprints.
- Drawing the chamber, the banner "Someone else's lamp. You take its oil." and the whoomp sound.
- Speed. In my throwaway build, the debug suite took about 4 seconds instead of 1, mostly in the older whole-run tests, because every step and every fingerprint now carries the chamber. Hashing the fixed part of the chamber once would help, and `AGENTS.md`'s "about a second" will then need updating.
- `out\build\windows-debug\tests.exe` is still the old one, because the new tests can't link yet. Build before running `ctest`, or it will pass misleadingly.

**What the contract should settle but couldn't**
- **Do the two lost cavers have to lie apart?** Now they can lie close enough that one walk takes both oils and shows the banner twice. I estimate that happens in about half a percent of chambers.
- **Should sparks, and later glowcaps, keep out of rock?**
- **How will the browser build reach the records?** The golden test finds `tests/records` beside its own source file, so the browser build will need those files embedded.
- **Does `stand_still` show a fall?** Its record is 150 seconds long and may not reach one. A stand-still fall within 3 minutes is a balance aim, not something a record can promise.

One slip to own: early on I wrote a timing program into the session's scratchpad, outside the game folder, against the brief's rule to change nothing outside it. I deleted it and kept all later scratch work inside the game folder's `out` directory.

To check: compile each test object with Ninja as `AGENTS.md` describes, run `tests/borders.cmake`, and build `Wickstand`.
