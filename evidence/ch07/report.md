# The Builder's Reports, Chapter 7

A fresh Claude instance (Claude Opus 5.5, as a Claude Code subagent), given only the game's folder on `main`, the standing orders, the documents they point to, and the brief, on 10 November 2026. Before it started, the reader's own step was committed: Chapter 7's contract, in `src/rules` and `tests/contracts`. Each report is word for word.

## Report 1: The Brief

It took 31 minutes, 124 tool uses and about 379,000 tokens.

---

I've done Chapter 7: every test passes, in Debug and Release, and nothing is committed. All paths below are under `C:\LCPPBBG\WITH AI\game`.

**What I changed**
- **Rules:** I wrote the code behind the new headers without changing any header, and `Rng.cpp` and `Hash.h` are as you wrote them. `Fight.h`'s existing private members were enough, so I added none. The new code is in `src\rules\Turns.cpp`, `Effects.cpp`, `View.cpp`, `Record.cpp` and `Enemy.cpp`, plus two headers that only the rules include (`Resolver.h` and `ChoiceText.h`). Every effect and target in the headers works, not just the ones the starting cards use.
- **Tests:** two things in the contract weren't wired up:
  - `Chapter07Tests.cpp` wasn't listed in `tests\CMakeLists.txt`, so it never ran. It's listed now.
  - `RECORDS_DIR` wasn't defined anywhere. It now points at `tests\records`.

  The golden test made `tests\records\first_fight.txt` and `first_fight.hash`. Please commit both, as the test says. I also added 19 tests of my own in `tests\engine\` for the parts the contract doesn't reach.
- **Game:** each fight is the starting deck, shuffled from a new random seed, against the Pale Crawler.
  - The screen shows the seed and "Light 6 (Bright)".
  - Above the Crawler it shows "Next: Attack 6" in the Bright, "Next: Attack" in the Dim, and "Next: ?" in the Dark, straight from `seenIntention()`.
  - When a fight ends, the game saves `saves\<seed>.txt` beside `Wickdown.exe` and shows the fight's final hash. A New Fight button replaces Start Again.
  - Saving goes through a new `src\platform\Files.cpp`, since files are the platform's job.
- **Runner:** `runner.exe replay <file>` prints the final hash. With no arguments it now plays the starting deck with seed 42.
- **`AGENTS.md`:** I added notes on saves, replays and the golden records. I also added a warning that after a failed build, CTest reruns the old `tests.exe` and still says everything passed.

**How I checked it**
- Debug and Release both build with no warnings under `/W4 /WX`, and CTest passes in both: 63 test cases plus the include check. The Release tests replay the golden record the Debug run made and get the same hash.
- I drove the real game with scripted clicks and saved four fights. For each, `runner replay` printed exactly the hash on the end screen, in both builds. Pictures of Bright, Dim, Dark, a loss and a win are in `out\shots\chapter-07`, which git ignores.
- The game starts with the offscreen driver, and the runner gives a clear message for a missing file, a file that isn't a record, another version, or a refused choice.
- **To check it yourself:** finish a fight, then run `.\out\build\windows-debug\runner.exe replay .\out\build\windows-debug\saves\<seed>.txt`. It should print the number on the end screen.

**Choices I made without being told**
1. A turn starts in this order: last turn's Guard runs out, the lamp burns, Stamina refills, then you draw. That way, Guard gained as a turn starts lasts the turn.
2. Once a fight is decided, the rest of that card or that enemy turn doesn't happen. If you and the last enemy reach 0 together, you lose. This could matter once healing arrives, since health carries over between fights.
3. `Intention` has no way to say "nothing", so a dead enemy, the test dummy, and a place with no enemy all come back as Dark. The screen shows nothing above a dead enemy.
4. In the Bright, the number shown is an attack's first damage, a guard's first Guard, or a trick's first effect.
5. The shuffle at the start of a fight sends no `Shuffled` event; only reshuffling the discard pile does. Chapter 5's test expects the turn to start straight after the fight does.
6. The Light and Stamina only send an event when they actually change, so Trim the Wick at Light 10 sends none.
7. An enemy move aimed at a "chosen" enemy hits no one, and a random-enemy attack picks again for each hit.
8. The game and the runner each set up the fight themselves, rather than me adding a rules function you hadn't asked for. Until the run records how a fight began, those two setups must stay the same.
9. I left out the Dark's extra 2 damage, because the design puts it in Chapter 11.

**Noticed, left alone**
- `tests\CheckIncludes.cmake` doesn't list `Record.h` as a shared header, though `ARCHITECTURE.md` lists the record under "Where the Parts Meet". It makes no difference today.
- The test wrote the golden files with Windows line endings. Git will store them with Unix ones, so `git add` may print a warning about that.

## Report 2: Through the View (Follow-Up 1)

When it finished, the session's counters stood at 39 minutes, 175 tool uses and about 443,000 tokens.

---

The game now draws everything from `fight.view()` and never reads `fight.state()`. Debug and Release build cleanly, and all 63 tests plus the include check pass in both. Nothing is committed.

**What changed** (all under `C:\LCPPBBG\WITH AI\game\src\game\`)
- `DebugDraw.cpp`, `DebugFight.cpp` and `DebugWords.cpp`, with their headers, now take everything they show from the View: your numbers, the Light, the hand, how many cards each pile holds, the enemies and their intentions, and how the fight ended. Names and card text come from the catalog. `DebugWords.cpp` also read the state, to name enemies and moves in the event list, so I changed it too.
- The events are shown as they are. A click is matched against what the View shows.
- `fight.seed()` and `fight.choices()` are used only to save the record.
- `AGENTS.md` now states this rule for the game program, so the next session doesn't repeat my mistake. I also took out its line saying the end screen shows the hash.

**How I checked it**
- The golden record still replays to its saved hash in both builds, and the game starts with the offscreen driver.
- I drove the game with scripted clicks again: Bright, Dim and Dark intentions, an attack waiting for its target, a loss and a win. The new fights' records replay in the runner.
- The pictures in `C:\LCPPBBG\WITH AI\game\out\shots\chapter-07` are replaced. The old ones showed a seed and a hash the screen no longer has.

**What the screen needs that isn't in the View**
1. **Which choices are allowed.** This drives the faded cards, whether End Turn is lit, which enemy an attack can hit, and the hint above the hand. The game asks `fight.canApply()`, the fight's own yes-or-no check on a choice, which the architecture has screens use. It only answers about things the View already shows. I recommend keeping it that way rather than adding legal choices to the View. Yes or no?
2. **The seed and the final hash.** I had added both to the screen myself, and neither is in the View, so both are gone.
   - The end screen still says "Its record is saved as saves/<seed>.txt", because that comes from saving the record. Say if you want that line off too.
   - I recommend leaving the seed off during a fight: with the seed and the runner, someone could work out the draw pile's order.
   - The hash was how you could check a fight against its replay, so the check in my last report no longer works. The runner still prints a fight's hash, and Debug and Release print the same one. I'd have the game save the hash beside each record as `<seed>.hash`, the way the golden records are kept, so you can compare without the screen showing it. Yes or no?

## Report 3: The Hash Beside Each Record (Follow-Up 2)

When it finished, the session's counters stood at 41 minutes, 188 tool uses and about 456,000 tokens.

---

The game now saves each fight's final hash beside its record, as `saves\<seed>.hash`. `canApply()` and the end screen's line are unchanged. Both builds pass all 63 tests and the include check. Nothing is committed.

**What changed**
- `C:\LCPPBBG\WITH AI\game\src\game\DebugFight.cpp`: when a fight ends, the record is saved first and the hash after it. The hash file is just the number and a newline, like the golden `first_fight.hash`, with Unix line endings.
- If the record can't be saved, no hash is written, and the end screen says "Its record couldn't be saved" as before.
- `AGENTS.md`: the game program's rule now allows `fight.hash()`, for saving only. The section on records and replays says where the `.hash` file goes and that a replay should print its number.

**How I checked it**
- I played a lost fight and a won fight with scripted clicks. For each, the number in its `.hash` file is exactly what the Debug and Release runners print when they replay its record.
- I made a fight whose `saves` folder couldn't be created: it showed "Its record couldn't be saved", the log said why, and no hash file appeared.
- The pictures in `C:\LCPPBBG\WITH AI\game\out\shots\chapter-07` still match the game, since the end screen's line hasn't changed.
- To check it yourself: finish a fight, then run `.\out\build\windows-debug\runner.exe replay` on its `saves\<seed>.txt`. It should print the number in `saves\<seed>.hash`.

**One thing I added without being asked:** if the record saves but its hash doesn't, the end screen's line gets ", but not its hash" on the end. I couldn't make that case happen in a test, because it needs the fight's seed before the fight ends. It's two lines and reads plainly.
