# Wickstand's Bats and Rings Contract, Chapter 11

19 November 2026. A fresh Claude instance (Claude Opus 5.5, as a Claude Code subagent), given Wickstand's folder as its chamber left it (`b1ef91f`), its standing orders, and the brief in `contract-brief.md`, which it read from that file, word for word. The harness's counters at its hand-back stood at 150 tool uses, 641,403 tokens and 3,565,267 ms, about 59 minutes. What it said, word for word:

---

I've written the contract for the Drip Bats and the rings: headers and tests only, with no code behind them. Nothing is committed. The game still builds, and every test file compiles under `/W4 /WX`. The test program won't link yet: it's missing exactly the four new systems, `moveBats`, `bringRing`, `bringBats` and `mostBatsAt`. The borders-and-habits check passes on all 41 files in `src`.

To check the tests themselves, I briefly wrote a throwaway version of the systems in the working folder and ran everything against it. All 238 test cases passed except the golden runs, whose fingerprints changed as expected. I then deleted that code and restored the seven files it touched from git, so `git status` shows only the contract's files.

## What I wrote
- **`rules/world.h`:** `Bat` (with its own `id`, its `mate`, and a `BatMove` of Arriving, Circling, Tell, Swoop or Spent), `world.bats`, `pairDue` and `pairs`. Also `CreatureKind::DripBat`, `Crawler::wait` for the rings, and `Tally::dripBats` for the results screen.
- **`rules/events.h`:** `BatTell`, `BatSwoop` and `Ring` as asked, plus `BatPair` and `BatShriek`.
- **`rules/tuning.h`:** every bat and ring number, each beside the design's words.
- **`rules/systems.h`:** what each meeting does and the order of a step.
  - Each step goes ring, then pair, then steady crawlers, then the crawlers move, then the bats.
  - `biteCaver` handles bites and swoops together, lowest id first.
  - The pick and Hot Wick hit bats too.
- **Two new test files:** `tests/rules_bat_tests.cpp` (38 cases) and `tests/rules_ring_tests.cpp` (11). They cover every meeting the brief lists, and the dodge promise across six run times, eight bearings, both edges of the circle and a dipped light.
- **Earlier tests:**
  - `noCrawlers()` now stops the rings too, and there's a new `nothingComes()` that stops the bats as well.
  - Two earlier tests are now quiet runs: the ten-minute standing test and the oil walk. Bats or rings would otherwise break them.
  - The whole-runs test now also checks the limit of 300, one bat's turn at a time, and the bats' ids.
- **Version and golden runs:**
  - `kGameVersion` is now 0.4.0, and each record's `version` line matches.
  - All five golden fingerprints change, `wait_on_the_title`'s too, because the world they hash now includes the bats.
  - The builder should save the new fingerprints once every other test passes, and say so.
- `AGENTS.md` and `docs/ARCHITECTURE.md` have short notes on the new helpers and events.

## What I chose that the brief didn't say
- **The two extra events.** `BatPair` carries which pair of the run it is, so the look knows when to show the first pair's banner. `BatShriek` is the mate's longer shriek.
- **Where a swoop aims.** It aims at where the caver stands when the swoop begins, after the tell. It is straight, flies over stalagmites and crawlers, and stops short where it would enter the wall.
- **The pick against bats.** The pick hits bats whatever they're doing. A hit that doesn't kill a bat in its tell or swoop ends its turn, and the bat is spent straight away. Hot Wick burns bats but never ends a turn.
- **Turn order.** A mate whose partner just died goes first, then the bat that has waited longest, then the lowest id. A mate shrieks only if it survives the swing that killed its partner.
- **Arriving bats.** A fifth state, Arriving, covers flying in from the dark and climbing back after the flutter. That way the 160-pixel limit applies only to circling bats, which are dragged along if the caver outruns them.
- **Rings:**
  - They are all Pale Crawlers, 34 to 44 pixels past the light's edge, as in the prototype.
  - One wait is drawn for the whole ring, so they rush in together.
  - Where a ring meets rock, the blocked crawlers come out elsewhere round the ring, so a caver at the wall still gets the full count.
  - A ring is still reported when there's no room for any of it.
- **The limit of 300.** A pair needs room for both bats, under both the bats' limit and the 300.
- **Smaller points.**
  - A bat that dies over a stalagmite drops its spark at the stalagmite's edge.
  - After a fall, the bats circle close above the caver; after a win, they flee like crawlers.
  - The weave takes 3 seconds; that number is mine, from neither the design nor the prototype.
  - In the dodge test, "walking across" means within 30° of square to the swoop. The closest call there leaves 14 pixels against the 10 needed.

## What I left for the builder
- **All the code:** a new `bats.cpp`, plus changes to spawning, crawlers, the caver, the pick, `step.cpp`, `run.cpp` (the fingerprint must hash every new field) and `measures.h`, and the version in `record.cpp`'s example comment.
- **The five golden fingerprints**, to save at the end.
- **Finding where a swoop meets the wall.** Doing it in tiny steps made my throwaway's dodge test take 0.45 s in Debug; a coarse search took 0.1 s.
- **The look and the sound,** including the banner words in `words.h`.
- **The bats' drips.** These are left out entirely: they need the drip stream and a Drip event.

## What the contract couldn't settle
These are design questions for you:
1. **The 160-pixel limit against the light.** When the light reaches past 150, the design's limit of 160 from the caver beats "10 to 40 beyond the light's edge". Bats then circle inside the light, and a brighter lamp stops pushing them farther off.
2. **Eight bats at once.** "One at a time" and "2 to 4 seconds between swoops" can't both hold with 8 bats. Late in a run they queue, giving a swoop roughly every 1.5 to 2 seconds, which may break the aim of bats doing a quarter to a third of the damage.
3. **The pick may make swoops too easy.** Up to 6:00, a ready pick kills a swooping bat before it lands whenever no crawler is nearer. The balance runs should show whether that's acceptable.
4. **No golden run covers a ring.** None reaches 2:30, so the bot's records should include one that does.

To check it, in the developer PowerShell:
- `ninja -C out/build/windows-debug Wickstand` builds the game.
- `ninja -C out/build/windows-debug CMakeFiles/tests.dir/tests/rules_bat_tests.cpp.obj` compiles the bat tests, and the same with `rules_ring_tests.cpp.obj` for the rings.
- `ctest --preset windows-debug -R borders` runs the borders check.

`cmake --build --preset windows-debug` will stop at linking the test program until the builder's code exists.
