# Part 2 Review: `b1ef91f` to `caecd26`

This reviews the four commits from `b1ef91f` to `caecd26`:

- the Drip Bats' and the rings' contract (`04e9baa`);
- the bats and the rings (`6314de7`);
- the checks, AddressSanitizer and the one command (`ca58eca`);
- the dev screen, its calls on the run, saved records and the replay tool (`caecd26`).

I read them against `AGENTS.md`, `docs/DESIGN.md`, `docs/ARCHITECTURE.md` and `docs/DECISIONS.md`. Where a finding turns on what a job was allowed to change, I also read its brief in `evidence/wickstand` (ch11, ch13 and ch14).

I built `caecd26` in a clone of my own, outside the repository. There, `check.cmd` ended "all 3 presets built, and every check passed with each", with 17 of 17 CTest checks passing in each preset. Where a finding says "proved", a probe built against that clone showed it. Line numbers are at `caecd26`.

**In all: no must fix, 3 should fix and 14 could fix, plus one could fix from before these commits.**

The rules hold up well. Nothing in them makes a record replay differently on another build, and the parts' borders hold. The two worst problems are both outside play: a saved record can silently overwrite another, and `check.cmd` can pass after a step that crashed.

## 1. Bugs

### 1.1 Two records saved at one step get one name, and the second overwrites the first. Should fix.

- **Where:** `src/flow/dev.cpp:44-47`, `Flow::recordName`, with `src/app/files.cpp:21`, where `SDL_SaveFile` overwrites a file that's already there.
- **What's wrong:** The name is made only from the seed and the steps taken. The run is held while the dev screen is up, so a save, then any dev command, then a second save all fall on one step. So do a save, a card chosen, and another save. Both saves are reported as "Saved beside the game as" the same name.
- **Why it matters:** The first record is lost without a word, and it may be the one that showed the bug. Decision 17 promises that "two saved from one run never clash".
- **Proved:** a probe saved `seed-41-step-360.txt` with 2 calls. It then made a `health` call and saved `seed-41-step-360.txt` again, now with 3 calls.
- **Fix:** name a record by its calls as well as its steps, such as `seed-41-step-360-call-3.txt`. Both only grow within a run, so the pair never repeats.
  - Add a decision that replaces 17, and mark 17 "Replaced by" it.
  - Change the examples in `AGENTS.md`, `src/app/files.h:13` and `tests/flow_dev_tests.cpp:215`, and "a name of its seed and steps" in `docs/ARCHITECTURE.md`.
  - Add a flow test that two saves around a dev command get different names.

### 1.2 `check.cmd` passes a preset whose workflow ends with a negative exit code. Should fix.

- **Where:** `check.cmd:41`, `if errorlevel 1 (`.
- **What's wrong:** `if errorlevel 1` is true for 1 or more, so it misses a negative code. A crash ends with 0xC0000005, which the Command Prompt reads as -1073741819.
- **Why it matters:** Suppose `cmake --workflow` ends that way. The one command then moves on to the next preset, and it can still end with "every check passed" and exit with 0. `AGENTS.md` promises that "a failed build can't pass for a good one".
- **Proved:** a batch file ran a command that exits with -1073741819, inside a `for` block like `check.cmd`'s. It carried on and exited with 0.
- **Fix:** fail on any code but 0. Either write `cmake --workflow --preset %%~p || (...)`, with the two `echo` lines and `goto failed` inside the brackets, or add `if not errorlevel 0 goto failed` beside the test that's there. Then make it fail on purpose, as `AGENTS.md` asks after any change to it.

### 1.3 Skipping to 10:00 and setting the health to 0 wins the run at 0 health. Could fix.

- **Where:** `src/rules/run.cpp:273-282` (`setHealth`) and `src/rules/step.cpp:30`, where a step of play looks for the win before anything else. The promise is in `src/rules/run.h:87-88`: "At 0, the caver falls in the next step."
- **What's wrong:** The dev screen's skip goes up to 10:00 (`src/flow/dev.cpp:115`), which sets the clock to the last step before the end. Set the health to 0 then, before or after the skip, and the next step reports Win, the phase becomes Won, and the caver's health stays 0.
- **Why it matters:** The comment in `run.h` is wrong for that input. The results would also say "Your wick still burns" over a caver at 0 health. Nothing crashes, and normal play can't do this, since a bite comes after the step's win check.
- **Proved:** a probe on seed 7 called `skipTo(600)` and `setHealth(0)`, then stepped once. It ended at clock 72000, with health 0, phase Won and one Win event, and its replay matched.
- **Fix:** John's call, since `run.h` and `systems.h` are in the contract. Either the comment says that the win comes first when the next step reaches the run's end, or `setHealth` gets a rule for that step. Either way, add a test to `tests/rules_dev_tests.cpp`, also in the contract.

### 1.4 After a skip from before 0:45, the first ring's banner is lost. Could fix.

- **Where:** `src/look/look.cpp:51-61`.
- **What's wrong:** The look holds one banner, and the last event of a frame that sets one wins. A skip to 2:30 from before 0:45 makes one step bring the ring and then the first pair, since `bringRing` runs before `bringBats`. So "They come from every side" gives way at once to the Drip Bats' banner.
- **Why it matters:** 2:30 is where the dev screen's skip line starts, and it's the golden run's own case, so the most common skip hides the banner. Normal play can't do this, since the first pair comes at 0:45.
- **Proved:** for the events, Ring with count 1 and then BatPair with count 1 came in one step after `skip_to_the_first_ring.txt`'s skip. That the banner is lost I found by reading.
- **Fix:** let a ring's banner win over the first pair's within a frame, or queue the banners so that each one shows in turn.

### 1.5 Keys pressed after Save in the same frame end up in the saved record. Could fix.

- **Where:** `src/flow/dev.cpp:126-131`, where Save only asks for a save, and `src/app/main.cpp:157-163`, which saves in `SDL_AppIterate` after SDL has handed over every event of the frame.
- **What's wrong:** Press Save, then F1, then a key for the screen below, all in one frame. The record is then saved after that key's call: on the title it holds an extra `light`, and on the cards a `choose`. On the results, it's the next run's record.
- **Why it matters:** The file holds a run the dev screen never showed, though it's saved as that one. It takes three keys in one frame, so it's unlikely by hand.
- **By reading.**
- **Fix:** when Save is pressed, have the flow take the record's text and name at once, and hold them for the app to write. Then `tests/flow_dev_tests.cpp:232` could replay the text taken at the press against the fingerprint shown at that moment. Today it replays the record after more play.

### 1.6 The replay check counts no steps on a step line with spaces before it. Could fix.

- **Where:** `tests/replay.cmake:49`, `REGEX "^step "`.
- **What's wrong:** `readRecord` skips spaces before a line's first word, so ` step 0 0 120` is a good line of a record. The check doesn't count it.
- **Why it matters:** A record edited by hand can replay to its fingerprint and still fail the check with a wrong count of seconds. The game never writes such lines, but the check reads the format itself, so it should agree with the reader.
- **Proved:** a record with one such line replayed to its fingerprint, and the check said "its 0 steps make 0 whole seconds, but the replay tool printed 1 lines".
- **Fix:** `REGEX "^ *step "`.

### 1.7 The check of sizes reads files git never holds, and the one command runs personal presets. Could fix.

- **Where:** `tests/sizes.cmake:34` and `check.cmd:35`.
  - The first leaves out only `third_party`, `build`, `out`, `.vs`, `.git` and its own faults.
  - The second runs every preset that `cmake --list-presets` names.
- **What's wrong:** A tool's own folder inside the game's folder fails the check of sizes, though none of it is the game's code. A `.claude` folder whose `settings.local.json` holds a long line does, and so would `.vscode`. Also, `cmake --list-presets` lists the presets in a `CMakeUserPresets.json` too. Those have no workflow, so the one command fails on them.
- **Why it matters:** Both fail rather than pass, so nothing slips through. But either one blocks every job until someone works out why.
- **Proved** for `.claude\settings.local.json`. For the personal presets, by reading.
- **Fix:**
  - Have the check of sizes leave out the top-level folders whose names begin with a dot.
  - Put `CMakeUserPresets.json` in `.gitignore`.
  - Have `check.cmd` skip a preset that has no workflow, or say in `AGENTS.md` that a personal preset needs one.

## 2. Broken Rules

These hold everywhere I looked:

- The parts' borders hold.
- Every new type and function I read has its one-sentence comment.
- No line is over 80 characters, and no file is over 500 lines.
- No library was added.
- The contract changed only where a brief or John's follow-up allowed it, and each change has its line in `tests/contract.txt`:
  - the bats' contract was John's own commit;
  - `6314de7` changed no contract header, as ch11's brief asked;
  - the split of the bats' and the chamber's tests had John's leave, in ch13's follow-up;
  - the new `tests/rules_dev_tests.cpp` and `tests/records/skip_to_the_first_ring.txt` are what ch14's brief asked for.

One thing needs John's word.

### 2.1 `record.h`'s public part changed under an OK that named `run.h`. Could fix, by confirming.

- **Where:** `src/rules/record.h:17-24` and `:36-39`, which add three new kinds of call and `Call::value`.
- **What's wrong:** ch14's brief gave its OK "to add them to `run.h`'s public part". It didn't name `record.h`, which is in the contract too.
- **Why it matters:** The standing orders let a contract file change only when a brief says so. Here, though, the change is what the brief asked for ("so a record keeps it"), and it's the least that does it. Its line in `tests/contract.txt` changed too, so it stands out in the diff.
- **Fix:** none in the code. If John says his OK covered it, nothing changes.

## 3. The Same Run Everywhere

Nothing in these changes makes a record replay differently on another build. In the rules, I checked these:

- **Random draws:** each has a statement of its own, in `darkSpot`, `bringPair`, `bringRingOf`, `ringSpot`, `arrive` and `hurtCreature`.
- **Math:** from `<cmath>`, the rules use only the exact functions: `sqrt`, `fabs`, `floor`, `ceil`, `round` and `fmod`. Base's sine, cosine, arctangent and exponential come in through `fromAngle`, `angleOf` and `decay`.
- **Ties:** every choice between creatures breaks them by id. That's `goesBefore`, `nearestInReach`, `firstBiter` and `firstSwooper`, and `eachById`, which merges the crawlers and the bats by id.
- **Order:** `std::erase_if` keeps the creatures in the order of their ids.
- **The fingerprint:** it hashes the bats, the rings' waits and the pairs' schedule field by field, at fixed sizes.
- **The dev screen's calls:** they reach the run and the record as whole numbers.

All six golden runs, `skip_to_the_first_ring` among them, reach their stored fingerprints in the Debug, Release and AddressSanitizer builds. One thing could still let two replays part later.

### 3.1 The replay tool makes a record's calls with its own copy of `replay`'s switch. Could fix.

- **Where:** `tools/replay.cpp:101-121` (`makeCall`), which repeats `src/rules/run.cpp:364-386`.
- **What's wrong:** Visual C++ at `/W4 /WX` doesn't warn when a switch on an enum leaves a case out, since warning C4062 is off by default. A new kind of call added to `replay` but not to `makeCall` would build without a word.
- **Why it matters:** `--seconds` would then replay a different run from the one `replay` makes. Two builds' lines would then be compared on the wrong run. `tests/replay.cmake`'s check of the last line catches it only if a golden run uses the new call.
- **Proved:** a switch with a case left out compiled cleanly at `/W4 /WX`. All 28 of the game's and the tools' source files still compile with `/w44062` added.
- **Fix:** add `/w44062` to `wickstand_settings` at `CMakeLists.txt:51`. It turns C4062 on, as `-Wswitch` in `-Wall` does for the other compilers. Later, a brief could put one way of making a call on a run in the rules' front, so that the tool and `replay` share it.

## 4. Missing Checks

### 4.1 The check of the contract misses a contract file that nobody listed. Should fix.

- **Where:** `tests/contract.cmake`, in its loop over the list's rows, from line 71.
- **What's wrong:** It checks only the files that `tests/contract.txt` lists. Say a job adds a file of the rules' tests, a helper they share, or a golden record, and nobody lists it. That file is never checked, and later changes to it pass.
- **Why it matters:** `AGENTS.md` says what the contract is by kind: the rules' fronts and `systems.h`, the rules' tests with the helpers they share, and the stored records. Nothing compares that with the list. This change listed both of its new contract files, so it worked this time, but only by memory. Decision 15 says that memory isn't enough.
- **Fix:** have the check also find the files of those kinds and fail on one the list doesn't hold, printing the line to add. That's `tests/rules_*.cpp`, `tests/rules_*.h`, `tests/records/*.txt`, and the rules' fronts with `systems.h`. Plant an unlisted file in `tests/contract`, with its line in `expected.txt`.

### 4.2 The replay check's every-second faults are never shown to fire. Could fix.

- **Where:** `tests/replay.cmake:105-141`, and `tests/replay/expected.txt`.
- **What's wrong:**
  - All three planted records fail before the every-second half runs. So its three faults, for the count of lines, a line's steps and the last line, are never shown to fire, as decision 15 asks of each check.
  - Line 130 matches the time at the start of each line against any time at all, so a line for the fifth second that began "0:00" would pass.
  - Lines 90 and 108 use `ERROR_QUIET`, so a fault says only that the record couldn't be replayed, though the tool prints why.
- **Fix:** build the time wanted from `second`. Capture the tool's errors with `ERROR_VARIABLE`, and put them in the fault. Plant the every-second faults with a stand-in for the tool, such as a small script that prints too few lines.

### 4.3 The program's test brings up the dev screen while the lamp is still lighting, so its commands make no call. Could fix.

- **Where:** `tests/app_tests.cpp:146-158`.
- **What's wrong:** The comment says the dev screen's commands are made. But the keys arrive about half a second after the lamp is lit, well inside the 1.1 seconds it flares, and the commands don't act then.
- **Why it matters:** The test passes without making a single call through `main.cpp`, so it doesn't show what its comment says.
- **Proved by timing:** the whole test takes about half a second in Debug and in Release.
- **Fix:** run frames until about 1.2 seconds of SDL's ticks have passed before the dev keys, which adds under a second. Or say in the comment that the commands are pressed but don't act. The flow's tests cover the commands themselves.

### 4.4 Tests these changes should have added. Could fix.

- A flow test that the wait after a fall or a win doesn't run out behind the dev screen, as `src/flow/flow.cpp:123-129` says it doesn't. Only the cards' wait is tested, at `tests/flow_dev_tests.cpp:259`.
- A flow test that the dev screen makes no call while the lamp is lighting, or after a fall or a win. Only the title and the cards are tested.
- A rules test for 1.3, whichever way John settles it. It goes in `tests/rules_dev_tests.cpp`, which is in the contract, so it needs his leave.
- A golden run that uses `health` and `give`. Only `skip` is in one so far, and the golden runs are what will prove that the browser build makes the same runs. The dev calls' replay test compares a build only with itself.

## 5. Trouble Later

### 5.1 The five CMake checks each carry a copy of the same harness. Could fix.

- **Where:** `tests/borders.cmake`, `tests/sizes.cmake`, `tests/test_files.cmake`, `tests/contract.cmake` and `tests/replay.cmake`.
- **What's wrong:** Each repeats about 40 lines: making paths full, `fault()`, and the comparison with `expected.txt` that ends it. The folders of planted faults are listed by hand too. For example, `tests/test_files.cmake:28` leaves out `borders`, `sizes`, `test_files` and `contract`, but not `replay`, which holds no C++ today.
- **Why it matters:** A fix to one has to be made in five places.
- **Fix:** move the shared lines into a `tests/check_common.cmake` that each check includes, with one list of the folders of planted faults.

### 5.2 Four contract files are near 500 lines. Could fix.

- **Where:** `tests/rules_bat_tests.cpp` has 454 lines, `src/rules/tuning.h` 441, `tests/rules_worlds.h` 437 and `src/rules/systems.h` 405.
- **Why it matters:** Only a brief can split a contract file.
- **Fix:** the next brief that adds to one of them should plan its split.

### 5.3 Three functions called `clockText`, and three writers of a fingerprint's hex. Could fix.

- **Where:**
  - `src/look/dev.cpp:38` writes 2:30.42, and `src/look/screens.cpp:50` writes 2:30. Both are in one part whose files share `paint.h`, and `tools/replay.cpp:81` has a third.
  - A fingerprint is written as 16 hexadecimal digits in `tools/replay.cpp:61`, `tests/rules_golden_tests.cpp:81` and `src/look/dev.cpp:56`.
- **Why it matters:** One `clockText` is easily taken for the other. And the hex has to stay alike in all three places, or a fingerprint on the dev screen can't be compared with a stored one by eye.
- **Fix:** rename the dev screen's, such as `clockWithHundredths`. Leave the three hex writers alone unless a brief puts one writer in the rules' front.

### 5.4 The record's example names an old version. Could fix.

- **Where:** `src/rules/record.cpp:9`.
- **What's wrong:** It shows `version 0.3.0`, but the game is at 0.4.0.
- **Fix:** make it `version 0.4.0`.

## From Before These Commits

`CMakeLists.txt:17` comes from the skeleton. It refuses `/fp:fast`, `/fp:contract`, `-ffast-math`, `-Ofast` and `-ffp-contract=fast` or `on`. It doesn't refuse `-ffp-model=fast` or `aggressive`, `-funsafe-math-optimizations`, `-fassociative-math` or `-freciprocal-math`. Emscripten's Clang takes all of them, so they're worth adding when the browser build begins. Could fix.

## Done Well, Though It Might Look Odd

Leave these as they are.

**The rules and the record**

- `readRecord` refuses a `give` outside 0 to 255 (`src/rules/record.cpp:125-129`), since that's all an `Upgrade` can hold. So every give that a run can note reads back as it was.
- `skipTo` sets the clock a step short of its time and sets the lamp's reach afresh. So a ring comes in the next step, out at the new edge of the light, as decision 16 says.
- The golden runs' fingerprints changed in `6314de7`, and their `version` lines in `04e9baa`, on purpose, since the bats change play.
- `moveBat` returns early for a bat in its tell, so a bat hanging still is neither shoved nor carried along.
- `clearRun` skips its probes when the whole swoop lies inside the wall's nearest reach.
- Each dead bat makes its own `Rock`. That's cheap, since a `Rock` reads the chamber only when it's asked something.

**The flow and the app**

- The flow makes no dev call when the commands wouldn't act, though the run would note one, so lines that change nothing stay out of records.
- The app saves a record in `SDL_AppIterate` before the flow advances. So the flow never touches files, and the record holds the run shown, but for 1.5.
- `advance` still takes the run's events while the dev screen is up, so an event such as Lit isn't carried over to later.
- W and S now give Up and Down as well. That's harmless, since only the dev screen reads them, and on the title any key lights the lamp.
- `SDL_CreateDirectory` succeeds when the folder is already there, so later saves into `records` work, though the test saves only into a new folder.
- The pieces of a record's name, "seed-" and "-step-", are in `src/flow/dev.cpp`, not `words.h`. They make a path that the app writes and the replay tool reads, not words for a reader, and the flow can't reach `words.h` anyway.

**The look**

- The dev screen writes a fingerprint in lowercase hex, as the `.fingerprint` files and the replay tool do, so the three can be compared by eye. The plain look draws with SDL's font, which has lowercase letters. The capitals-only pixel font, when it comes, will need a to f, or that comparison is lost.
- The splits of the look and of the flow's tests moved code unchanged. Every line of `6314de7`'s `look.cpp` is in the new files but for two rewrapped function headers. Every line of `b1ef91f`'s `flow_tests.cpp` is too, but for the helpers that became inline in `flow_scripts.h`.

**The replay tool and the checks**

- `printEverySecond` keeps its own loop of steps rather than calling `replay` for each second, whose time would grow with the square of the run. The check of its last line keeps the two honest, apart from 3.1.
- `tests/replay/records/unread.fingerprint` is there on purpose, so that `unread.txt` reaches the tool instead of failing for want of a fingerprint.
- The planted records name 0.4.0, so a change of version makes `replay-finds-faults` fail loudly rather than be forgotten.
- `tests/sizes.cmake` swaps `\`, `;`, `[` and `]` for other marks of the same length before splitting a file into lines, since CMake's lists treat them specially. For a long line, it counts UTF-8 characters rather than bytes.
- `tests/contract.cmake` turns Windows line endings into Unix ones before it hashes a file's text, and it takes capital hex.
- `check.cmd` leaves only by `goto failed`, goes back to its folder after `VsDevCmd.bat`, and fails when it finds no preset.
- The AddressSanitizer build drops `/RTC1`, links with `/INCREMENTAL:NO` and copies `clang_rt.asan_dynamic-x86_64.dll`, as `AGENTS.md` says. Release is `/O2 /fp:precise` with no `/arch`, so no fused multiply and add can appear.

## What I Couldn't Check

- The browser build, which doesn't exist yet, and its flags.
- How the dev screen, the bats and the rings look on a real screen, since no window was shown.
- Whether `check.cmd` can pass after Ctrl+C, which needs a person at the keyboard.
- Whether the dev screen's tests were written before its code, as ch14's brief asked, since the history holds the job as one commit.
- Whether the tools in use make `.claude` or `.vscode` folders inside the game's folder (1.7).
