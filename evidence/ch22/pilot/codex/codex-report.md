# Independent review of Part 3

Reviewed `git diff c7c7b61 a29933a` in the `pilot` worktree. File and line references are to `a29933a` unless a different commit is named.

## How a play reaches the table

To play Pick Swing at the Pale Crawler, `src/screen/debug/FightScreen.cpp` turns the pointer event into a point and hands it to the table. `src/screen/table/CardTableInput.cpp` turns the chosen hand slot and enemy slot into a `Choice::play` after asking whether it is legal. In an expedition, `src/game/RunGame.cpp` passes that Choice to `Run::apply`. `src/rules/RunAllows.cpp` delegates the fight check to `src/rules/Fight.cpp`, which checks the hand slot, Stamina and living target. A refusal changes nothing. An accepted choice runs through `src/rules/FightSteps.cpp` in the same call. The card leaves the hand, the rules spend its Stamina, apply its effects and triggers, and put it in its destination pile. The call returns a boolean. Callers read the Events through `events()`, and `src/rules/RunSteps.cpp` copies the fight's new Events into the run's log and settles a fight that ended.

`src/rules/Fight.cpp` builds the View from the fight. It exposes the piles, numbers, enemies and only the intentions the Light permits. It sorts the draw pile by card number to conceal its draw order. `src/screen/table/CardTable.cpp` detects new Events, `Playback.cpp` schedules them using `Timings.h`, and `Shown.cpp` applies each beat to the table's displayed copy. `src/screen/EventCue.cpp` selects the beat's sound. The table uses the final View when playback finishes. The rules have already finished the Choice before that playback begins.

An `end` runs through `src/rules/FightSteps.cpp`. It discards cards except Kept cards, takes away unused Stamina, ticks the caver's statuses and runs turn-end triggers. Living enemies lose their Guard, make their planned moves and tick their statuses. If the fight is still on, the next turn clears the caver's Guard, burns Light, restores Stamina, draws the hand, runs turn-start triggers and plans enemy moves. In practice, `src/rules/TakeBack.cpp` can restore the last eligible choice's snapshot, including the event count and next card number. A run, an ended turn or fight, a draw, a random number, or a rise in Light can prevent Undo. `src/rules/Record.cpp` replays the choices from the same setup and seed. The numbered streams in `src/rules/Rng.cpp` keep the result deterministic, and `src/rules/Fight.cpp` hashes the resulting state and Events. A run also checks the data fingerprint in `src/rules/Run.cpp`.

## Bugs

### 1. An interrupted autosave can destroy the previous save

**Must fix.** `src/game/RunGameSaves.cpp:75` opens the only Carry On file for writing through `src/platform/Saves.cpp:28` without first staging a complete replacement. A short write or interruption can leave the slot unreadable. A partial write ending after a complete Choice line can also look like a valid earlier save because `src/rules/Record.cpp:381` reads Choices to the end of the available text. The same save failure only reaches the screen through the fight table at `src/game/RunGame.cpp:434`, so a player whose save failed at a trader or on the map may quit unaware. Write a sibling temporary file, check that the write and close succeeded, then atomically replace the live file. Surface a failed save on the run screens and the title. Test that a failed replacement leaves the previous record byte for byte and that a later successful retry replaces it.

### 2. An approved rule change invalidates existing records with the same version and data

**Must fix.** `src/rules/RunAllows.cpp:97` now refuses a camp trim at full Light. Before `f5513a7`, the same Choice was legal and consumed the camp visit, as the assertion in `tests/contracts/Chapter16CampTests.cpp:76` at `c452718` shows. Between `c452718` and `a29933a` the shipped data is identical, the fingerprint computation gained only a comment, and `src/rules/Record.h:25` still declares version 2. A run from the earlier build with `camp trim` at Light 10 therefore passes the header checks at `src/rules/Run.cpp:173` and fails during replay at the trim. This is reproducible with the same valid tuning on both revisions and `lamp` set to 10. The new cache fallback can also change replay results for a catalog whose unique finds are exhausted. The owner's decision is needed on either versioning or explicitly supporting the old choices. Keep a record made before the change and verify that it replays under the old rules or is rejected as an old version before applying any Choices.

### 3. An intention can stay visible while the table is in the Dark

**Should fix.** `src/screen/table/Shown.cpp:198` copies the old intention from the starting View. The LightChanged beat at `src/screen/table/Shown.cpp:272` changes only the displayed Light, while `src/screen/table/TableEnemies.cpp:114` keeps drawing that old intention. Play Douse in the Bright with a living enemy that has a full intention. During the Dark portion of the animation the panel can still show the old move name and damage, even though `src/rules/Fight.cpp:325` already hides those details. Suppress details on beats whose visibility no longer matches the cached intention. Use the final rules-provided View when playback settles. Test a frame after Douse's LightChanged beat while playback is still active, including an assertion on the enemy panel. The existing lamp test at `tests/screen/table/PlaybackTests.cpp:142` checks the lighting and leaves the panel unchecked.

### 4. Legal trader stock can put wares completely off screen

**Should fix.** `src/content/TuningFile.cpp:32` accepts ten cards and `src/content/TuningFile.cpp:33` accepts five finds, as `docs/DATA.md:213` specifies. The trader centers one fixed-width row for each at `src/screen/run/TraderDiscovery.cpp:121` and `src/screen/run/TraderDiscovery.cpp:127`. At ten cards the row spans 1,944 units on a 1,280-unit canvas. Its outermost cards have bounds of −332 to −152 and 1,432 to 1,612, so they are outside the normal drawing and clicking area. At five finds the outer two are clipped. Page the stock or lay it out in rows, keeping each visible button mapped to the original stock slot. Extend the existing default-stock test at `tests/screen/run/RunScreenTests.cpp:175` to draw and buy the outer wares at the documented maxima.

### 5. The deck picker can offer a choice whose only valid card is unreachable

**Should fix.** `src/screen/run/ButtonScreen.cpp:147` limits the picker to the first 28 cards and adds only a Back button. Camp enables Mend a Card by searching the entire deck at `src/screen/run/RewardCamp.cpp:125`, as a discovery does when it checks whether its option can be taken at `src/screen/run/TraderDiscovery.cpp:68`. With a 29-card deck whose only mendable card is last, the enabled option opens a picker with no usable card. At a trader the same limit prevents leaving any later card behind. Add paging or scrolling to the shared picker and return the actual deck index. In a screen test, reach index 28 and check the exact Choice produced.

### 6. Mixer teardown races the lamp callback

**Should fix.** `src/sound/MixerParts.cpp:416` writes `parts.flickering` on the game thread without the mixer lock. The stopped-track callback reads it at `src/sound/MixerParts.cpp:112` when the audio device finishes a flicker or its wait. Quitting in the Dim can make those operations overlap. The resulting C++ data race is undefined behavior. Clear the flag under the same mixer lock used for mood updates, or unregister the stopped callback under the mixer's synchronization before destroying the mixer. The current mixer tests use `Output::Memory`, which exercises the audio but does not cover concurrent device teardown.

### 7. Carry On can report the health from the start of the fight

**Should fix.** `src/game/RunGameSaves.cpp:67` takes the Carry On health from `RunView`. The run commits the fight's health to that view only in `src/rules/RunSteps.cpp:192` at the end of a fight. Leave a fight for the title after an enemy hurts the caver and the summary can say 50 of 50 while resuming correctly at the lower health. Use the active fight's View for health when the run is in its Fight phase, and the RunView elsewhere. Check both the summary and the resumed table from a save made after nonlethal damage.

## Broken rules

### 8. A screen reads the fight beyond its View, and the game reads saves outside the platform

**Should fix.** `src/screen/run/EndScreens.cpp:311` reads `FightState::won` even though the fight's View already exposes `won`. `src/game/RunGame.cpp:218`, `:252` and `:353` similarly select screens from the run's state. `docs/ARCHITECTURE.md:79` assigns screen selection to the View. `src/game/RunSave.cpp:11` independently reconstructs the platform's save path and calls SDL to load it, so the browser storage port would have to change game code as well as platform code. Use the Views and put save reads and path construction beside save writes in the platform. Add rule checks for direct state reads and save I/O in the affected callers.

## Missing checks

### 9. The runner's green check does not show that it replayed a legal run Choice

**Should fix.** `tests/CheckRunner.cmake:171` builds a run record with just its header and checks that it produces the same hex output twice. The only Choice added at `tests/CheckRunner.cmake:182` is an illegal `end`. The checked-in golden records are all fights. A runner that accepts the header, rejects illegal Choices and hashes the initial run on success can pass this check while ignoring the effects of valid run Choices. The engine's run round-trip tests exercise legal Choices and compare two runs produced by the current rules. Add a pinned run record and expected hash, with valid Choices through a fight and an expedition screen, to the CLI check. Check the exit status of both successful invocations if retaining the repeat comparison, because the second invocation currently overwrites the first status.

### 10. The run sound test can pass with silent rewards

**Should fix.** The test at `tests/screen/run/RunSoundTests.cpp:182` clears the recorded cues, wins a fight, and checks that each cue it gets starts with `run.` and that two combat cues are absent. An empty list passes. Assert the actual reward cues in their expected order as well as the absence of combat cues. Add a case for the Warm Stone fixture from `tests/engine/RunPlaceTests.cpp:16` when covering arrival triggers. `src/rules/RunSteps.cpp:129` emits `FindWoke` outside a fight, but `src/screen/run/RunSound.cpp:50` filters it out because its enum entry precedes `RunStarted`. Distinguish where the event came from before choosing its cue so fight triggers remain the table's responsibility. The shipped JSON cannot request `place_entered` yet, so the missing arrival cue applies to a catalog with that rules-supported trigger.

### 11. The playback soak allows a capped fight to pass

**Could fix.** `tests/screen/table/PlaybackTests.cpp:265` stops each fight when it ends or when it reaches 300 choices. It checks both watched and skipped playback on each iteration, but makes no assertion that the fight ended. An endlessly repeating choice sequence whose display still matches the View can pass a case that promises to play each fight through. Keep the assertion on `differences()` at `tests/screen/table/PlaybackTests.cpp:303` and assert completion after the loop, with the foe and step in the failure output.

## Trouble later

### 12. The handoff still describes its own commit as pending

**Could fix.** `docs/HANDOFF.md:64` sends the next instance to pending merge documentation. `a29933a` has already moved the run's notes into the architecture document, added the two first comments and regenerated the map. Mark the merge documentation complete when next updating the handoff. `src/rules/Fight.h` is also already at the 500-line ceiling, so allow for a split before adding to it and obtain the owner's approval for changes to the shared header.

## Decisions and behavior worth preserving

- The latest approved camp rule and the versioning defect are distinct. `f5513a7` records the lead's approval for the camp and cache contract changes. The hard-fight fixture change in `ada6074` also records approval, keeps the reward assertions and excludes Blasting Caps so the fixture reaches the intended play.
- `src/rules/Run.h:261` and `tests/contracts/Chapter16DiscoveryTests.cpp:176` explicitly allow a named discovery to give an Old Helmet the hero already holds. Random finds exclude already held IDs, including broken finds. The contract at `src/rules/Run.h:310` also requires the full sum of an option's payments up front. Treat either change to those rules as an owner decision.
- The card table's numerical soak already compares its own playback with the View in every build. The Debug-only guard in `src/screen/table/CardTable.cpp:284` controls the warning drawn on screen. `tests/screen/table/PlaybackTests.cpp:303` checks the underlying differences directly.
- The mixer keeps muted music layers advancing with the audible layers. `src/sound/MixerParts.cpp:212` sets their fade targets so they can return in step. The canvas tests also distinguish fitted picture geometry from actual decoded PNG size and alpha, as checked in `tests/contracts/Chapter21FitTests.cpp:156` and `tests/canvas/CanvasPictureFileTests.cpp:37`.

## Coverage and verification

I read the complete game save/load, run-choice and outcome paths, the card table input and playback implementation, the run and fight cue dispatch, the mixer implementation, the trader and deck picker, the runner check and the docs check. This included `src/game/RunGame.cpp`, `RunGameSaves.cpp` and `RunSave.cpp`, `src/platform/Saves.cpp`, `src/rules/Run.cpp`, `RunAllows.cpp`, `RunSteps.cpp`, `RunOutcomes.cpp` and `TakeBack.cpp`, `src/screen/table/CardTable.cpp`, `CardTableInput.cpp`, `Playback.cpp` and `Shown.cpp`, and `src/sound/MixerSound.cpp` and `MixerParts.cpp`.

I skimmed the drawing and picture integration, the map generator, content and fingerprinting, build configuration, and the commit and contract history. I read the table playback and run-sound tests in full, traced the other tests and documentation cited above, and sampled the remaining test families and data entries. The asset inventory and vendored dependencies were sampled only where they touched a finding. The layout, save failure and audio race findings come from tracing the code and checking bounds. The automated run used neither an interactive playthrough nor fault injection.

`powershell -NoProfile -ExecutionPolicy Bypass -File .\check.ps1` ran at `a29933a` with SDL video set to offscreen and audio set to dummy. It exited 0. CTest passed all 13 checks in each of Windows Debug, Release and AddressSanitizer.
