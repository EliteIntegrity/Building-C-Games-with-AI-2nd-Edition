# Wickstand's First Contract, Chapter 6

19 November 2026. A fresh Claude instance (Claude Opus 5.5, as a Claude Code subagent), given Wickstand's folder with the skeleton committed as `7383292`, its standing orders, and the brief in `contract-brief.md`, which it read from that file, word for word. It was cut off once by the usage limit early on, and resumed after the reset with a message to carry on. The harness's counters at its hand-back stood at 56 tool uses, 386,230 tokens and 3,126,414 ms, about 52 minutes of work. What it said, word for word:

---

I've written the contract for the first playable slice: the front headers, a new header that declares each system, and 108 new test cases across seven files. Nothing is committed. Everything compiles with no warnings, and the game still builds and runs. The test program stops at the link, as a contract with no code behind it should, missing 17 functions: the 15 systems plus `Run::offer()` and `Run::choose()`. That list is the next session's work.

None of the new tests has run, since there's no code yet. I checked every number in them by hand, but one could still be wrong. If the builder finds a test that contradicts the design, it should say so rather than bend the code to fit.

## What I wrote
- **The front, as the brief names it:**
  - `run.h` gains `offer()` and `choose(place)`, and says what a step does in each stage.
  - `world.h` holds `caver`, `crawlers`, `sparks`, `lamp` and `level`, plus the clock, the pick, the upgrades taken and a tally of kills. Every crawler has an `id` for life.
  - `events.h` gains the eight events. Each event carries what the look and sound will need, such as which creature, what hit it, how hard, and where.
  - `tuning.h` holds every number, each beside the design's words.
  - `Upgrade` runs from `quick_hands` to `second_wind`, then `field_dressing`.
  - `record.h` gains choices, written as a "choose 2" line in a record's text.
- **`src/rules/systems.h` (new):** one function per system, so a test can run just one on a world built by hand. It also has `playStep`, which writes the order of a play step down in one place.
- **Tests:** one file each for the caver, pick, crawlers, sparks, upgrades and lamp, plus a step file. The step file covers things meeting in one step, the hold for a card, the fall, the win, and whole runs replayed to their fingerprints with choices in the record. Shared helpers are in `tests/rules_worlds.h`.
- **Docs:** I put three small lines right in the architecture where the contract differs from it, and added two notes for the next session to `AGENTS.md`.

## The one earlier test I changed
"At 10:00 the dark draws back" stands the caver still for ten minutes. With crawlers coming at the design's rates it would fall in about three, so the test could never pass once the slice is built. I changed only its setup, to a run with no crawlers; its checks are unchanged. I linked the skeleton's own tests on their own against the new headers, and all 46 pass.

## What I chose that the brief didn't say
- **Order of a play step:**
  1. The clock moves, and the win comes first, before anything else in that step.
  2. The caver walks, crawlers come out, and crawlers move.
  3. Bites: a fall ends the step there.
  4. The pick, then Hot Wick, then sparks and levels, then Second Wind.
  5. The lamp's reach is set at the end, then the offer is drawn.
  - A killed crawler leaves the world at once, and within a swing, events go in order of id.
- **Reading the geometry:**
  - Reach is measured from the caver's middle to the edge of a body.
  - "Nearest" is also by edge, with ties going to the lowest id.
  - A body only partly inside the arc counts as hit.
  - "In the light" means a crawler's middle is inside the reach.
  - The "heart" is half the reach.
- **Cards:**
  - `choose(place)` counts from 0.
  - Every call is recorded, even ones that take nothing.
  - Cards are drawn one at a time, weighted.
  - Field Dressing fills every empty place, so an offer of one upgrade and two Field Dressings can happen.
- **Crawlers:** they come at a steady pace, not at random. Any that come due while 300 are out are dropped, not saved up. "A quarter faster from 9:00" is included, since it's a rate rather than a ring.
- **Other behaviour:**
  - The pick is ready at the start; the prototype waited 0.4 seconds.
  - Second Wind and Hot Wick work a little every step. Hot Wick reports a `CreatureHurt` every step, so it can send up to 120 a second per creature.
  - Sparks gathered after the win count in the tally but bring no level.
  - Nothing happens on the title.
- **Numbers the design doesn't give:** I took these from the prototype (read with git, without switching branches) and marked them "(the prototype's)" in `tuning.h`. Examples are how fast the caver speeds up, the knock-backs, the crowding gap, the hurt dip's 0.45 seconds and spark flight. "About a second" for the flare became 1.0 second.

## What I left for the builder
- All the code behind the 17 functions.
- Each stage's step, as `run.h` describes it.
- Replaying choices, and writing and reading "choose" lines.
- A fingerprint that covers the whole world, field by field.
- Crowding fast enough for 300 crawlers.
- The flow's card controls and the plain look, since the brief was about the rules only.

## What the contract should settle but couldn't
1. **Two names for one event.** `Win` and the skeleton's `Won` are one value, so the skeleton's tests still build. Should `Won` go once its test says `Win`?
2. **No chamber.** The brief's list leaves out the wall and stalagmites, so the floor is open. Does the next chapter bring them?
3. **Arc reading.** Is "whose body is inside the arc" meant as all of the body, rather than the part I chose?
4. **"Three times as often."** Drawn one card at a time, it only holds exactly for the first card. Across a whole offer it comes to about 2.7 times. The tests check the first card, and allow more than 2.4 times across an offer.
5. **Slow elders.** With the prototype's numbers, a slow elder can't be gone before the results come 4.5 seconds after the win, so that test gives it longer.
6. **Version.** Should `kGameVersion` go up when the slice lands, since old records won't replay the same?
7. **Test time.** The test run will take longer than the "about a second" `AGENTS.md` mentions.

## How to check it
In Visual Studio's x64 PowerShell, from the folder:
- `cmake --preset windows-debug` then `cmake --build --preset windows-debug`. It should end at the link with "17 unresolved externals", every one of them a declaration in the contract.
- `ctest --preset windows-debug -R borders` passes.
- To compile one test file alone: `ninja -C out/build/windows-debug CMakeFiles/tests.dir/tests/rules_pick_tests.cpp.obj`.

Files are in C:\LCPPBBG\WITH AI\wickstand:
- `src\rules\systems.h` (new)
- `src\rules\run.h`, `world.h`, `events.h`, `tuning.h`, `record.h`
- `tests\rules_worlds.h` (new)
- `tests\rules_caver_tests.cpp`, `rules_pick_tests.cpp`, `rules_crawler_tests.cpp`, `rules_spark_tests.cpp`, `rules_upgrade_tests.cpp`, `rules_lamp_tests.cpp`, `rules_step_tests.cpp` (all new)
- `tests\rules_tests.cpp`
- `docs\ARCHITECTURE.md`, `AGENTS.md`

**A correction, 20 November 2026.** The Part 1 consistency pass checked these counters against the transcript. They cover only the second sitting: the first ran from 12:59 to 13:24 on 19 November, with 47 tool uses in 24.5 minutes, until the five-hour usage limit stopped it. The whole job was about 77 minutes and 103 tool uses. The tokens are right.
