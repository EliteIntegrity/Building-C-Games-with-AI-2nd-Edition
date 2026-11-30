# Standing Orders

These are the rules for anyone working on this game, human or AI. Read them
before every job.

## The Project

A real-time survivors-like in C++20 with SDL3, for Windows first and the
browser later. Visual Studio 2026 is installed, with its CMake and Ninja.
SDL3's Visual C++ package is in `third_party/SDL3`, and the doctest test
library is in `third_party/doctest`.

What the game is, with its rules and its numbers, is in `docs/DESIGN.md`.
Read it before any job on the game.

How the code is built, part by part, is in `docs/ARCHITECTURE.md`, and the
decisions behind it, with their reasons, are in `docs/DECISIONS.md`. Read
the architecture before any job on the code.

## Rules

- Build with CMake, so Visual Studio can open the folder.
- Don't add or download a library without asking me first.
- Keep code lines to 80 characters and files to 500 lines, and give every
  type and function a one-sentence comment that says what it's for.
- Change the contract's files, which `tests/contract.txt` lists, only when
  a brief says to, and then change their lines in that list as well.
- Before you tell me a job is done, run `.\check.cmd` from this folder (see
  "The One Command"). A job isn't done until it ends by saying that every
  check passed.
- Don't commit. Tell me what you changed and how to check it, and I'll
  commit once I've looked.
- Ask before deleting anything you didn't make in this job.
- When you learn something the next session will need, such as how to build
  the game, add it to this file.

## Building and Running

- There are three builds, named in `CMakePresets.json`: `windows-debug`,
  for playing and testing; `windows-release`, which is optimized; and
  `windows-asan`, which builds only the tests and the replay tool, in
  Debug, with AddressSanitizer (see "Testing"). All use Ninja and Visual
  C++ for x64, and each builds in its own folder under `out/build`. Each
  also has a workflow preset of the same name, which configures it,
  builds it and runs CTest with it in one go, stopping if a step fails,
  such as `cmake --workflow --preset windows-asan`. A new configure preset
  needs a workflow preset of its name too, or the one command fails.
- In Visual Studio, open this folder (File > Open > Folder), pick
  `Windows Debug` or `Windows Release` from the configurations at the top,
  choose `Wickstand.exe` as the startup item, and press F5.
- From a command line, CMake, Ninja and the compiler aren't on the PATH
  until Visual Studio's x64 environment is set up. In PowerShell, from
  this folder:

  ```powershell
  $vs = "C:\Program Files\Microsoft Visual Studio\18\Community"
  Import-Module "$vs\Common7\Tools\Microsoft.VisualStudio.DevShell.dll"
  Enter-VsDevShell -VsInstallPath $vs -SkipAutomaticLocation -Arch amd64
  cmake --preset windows-debug
  cmake --build --preset windows-debug
  ```

  The `cmake --preset` line is needed only once for each preset.
  `Enter-VsDevShell` prints a "'vswhere.exe' is not recognized" line,
  which does no harm.
- The build makes `out\build\windows-debug\Wickstand.exe`, or the same
  under `windows-release`, and copies SDL3.dll next to it. Run it from
  there.
- Every warning is an error (`/W4 /WX`), so a build with a warning fails.
  Fix the warning rather than turning it off.
- SDL3's package has x64 libraries only, so always build for x64.
- The `build` folder from before the presets holds the design session's
  files, including `build/design-check/bot.cpp`, which the bot will borrow
  from. Leave it alone.
- The game opens the default speakers as it starts, in
  `src/app/speakers.cpp`, and SDL asks the sound for samples from a thread
  of its own. Without speakers, the game plays on in silence.
- To check that the game starts without showing a window or making a
  sound, run it with `SDL_VIDEO_DRIVER=offscreen` and
  `SDL_AUDIO_DRIVER=dummy` set. Nothing can press Escape then, so stop the
  process yourself once it has run for a few seconds. The test of the
  program itself does the same on every test run (see "Testing").

## Finding a Bug

- F1 brings up the dev screen, which is for us, not the player, and takes
  it down again, as Esc does. While it's up, the run is held. It shows the
  seed, the steps the run has taken, the time on its clock, its
  fingerprint, and how many crawlers, bats and sparks are out. Up and Down
  pick a line, Left and Right change it, and Enter does it: set the
  caver's health, 5 at a time; give a level of any upgrade; skip the clock
  ahead to a time, 15 seconds a notch from the first ring's, 2:30; or save
  the record so far. The first three work only while the run is being
  played and no cards are up.
- Each of its commands is a call on the run, `setHealth`, `giveUpgrade`
  and `skipTo` in `src/rules/run.h`, so the record keeps it as a line of
  its own, such as `skip 150`, and a replay makes it again. A skip sets
  the clock a step short of its time, so that whatever comes then, such
  as a ring, comes in the next step.
- A saved record goes in a `records` folder beside the game's program,
  such as `out\build\windows-debug\records\seed-7-step-18001-call-240.txt`,
  named after its seed and how many steps and calls it holds, so that a
  save never overwrites a different record, even one saved at the same
  step while the run was held.
- The replay tool, `replay.exe`, is built beside the game in every build.
  `.\replay.exe records\seed-7-step-18001-call-240.txt` prints the
  fingerprint the record's run reaches, which is the one the dev screen
  showed as it was saved. `.\replay.exe --seconds <record>` prints the
  fingerprint at every second of the record's steps, so to find where two
  runs of one record part, such as a Debug and a Release build's, compare
  what each prints, and the first line that differs is the second they
  part. The comment at the top of `tools/replay.cpp` says what each line
  holds.

## The One Command

Run this from this folder, in any PowerShell window, before you tell me a
job is done:

```powershell
.\check.cmd
```

- It builds every preset that `cmake --list-presets` lists, one after
  another, by running its workflow, so every check in "Testing" runs with
  every build. It sets up Visual Studio's tools for x64 itself, so no line
  is needed first. In a Command Prompt, it's just `check`.
- It stops at the first step that fails, whether a configure, a build or a
  run of CTest, says which preset failed, and exits with 1, so a failed
  build can't pass for a good one. Only when everything has passed does it
  end with "all 3 presets built, and every check passed with each" and
  exit with 0.
- With the builds up to date it takes about 15 seconds, and after a clean
  checkout a minute or two more.
- It's a batch file, not a PowerShell script, because Windows doesn't let
  PowerShell run scripts until told it may. Batch files keep Windows line
  endings, as `.gitattributes` says, since the Command Prompt can lose its
  place in one with Unix line endings.
- Inside it, every failure leaves by `goto failed`. An `exit /b` inside
  brackets lets the commands after it there run on, and those can set its
  exit code back to 0. A step fails by any exit code but 0, which the `||`
  after it catches, since `if errorlevel 1` misses a negative one, such as
  a crash's -1073741819. After changing it, make it fail on purpose, as
  with a file that doesn't compile and a line that's too long, and see that
  it exits with 1.

## Testing

- The tests are one program, `tests`, built with the game. They use the
  doctest library. After a build, run them all from the same PowerShell
  window with:

  ```powershell
  ctest --preset windows-debug
  ```

  CTest runs `tests`, the check of the replay tool, and four checks of the
  files themselves, each a CMake script in `tests`. The check of the
  replay tool is `replay`, in `tests/replay.cmake`, which replays every
  golden run with `replay.exe` and fails unless it prints the fingerprint
  saved beside each, alone and as the last of its fingerprints at every
  second, with a line for each second of the record's steps. The four
  checks of the files are:
  - `borders`, the check of borders and habits in `tests/borders.cmake`,
    which reads every file under `src`;
  - `sizes`, in `tests/sizes.cmake`, which fails on a line of code over 80
    characters or a file of code over 500 lines anywhere in the game, but
    for `third_party`, what builds make, and its planted faults. Code is
    C++, CMake, the presets and scripts, and no file is let off;
  - `test-files`, in `tests/test_files.cmake`, which fails on any file of
    C++ under `tests` that holds a doctest test case the test program
    doesn't list, such as one in a folder under `tests`, or one ending in
    `.cc`, which the build would miss;
  - `contract`, in `tests/contract.cmake`, which fails when a file listed
    in `tests/contract.txt` is missing or its text no longer has the hash
    listed with it, and when a file of the contract's kinds isn't listed
    at all.

  Each check also runs on planted faults, as `borders-finds-faults`,
  `sizes-finds-faults` and so on, which pass only if it finds exactly the
  faults in the `expected.txt` beside them, in `tests/borders`,
  `tests/sizes`, `tests/test_files`, `tests/contract` and `tests/replay`.
  And each runs on nothing, as `borders-fails-on-nothing` and so on, which
  pass only if it fails: a check that finds nothing to check fails, since
  passing on nothing would be a lie. The whole run takes about four
  seconds in Debug, two in Release and eight and a half with
  AddressSanitizer, nearly a second of which, or two with
  AddressSanitizer, is the check of the replay tool.
- The replay tool's planted records, in `tests/replay/records`, name the
  game's version as the golden runs do, so a job that changes
  `kGameVersion` changes their `version` lines too.
- Most of that time goes on whole runs, tens of thousands of steps, and
  Debug runs the rules several times slower than Release, so keep a step's
  work small. In Debug, every `std::vector` makes a heap allocation as it's
  made, even an empty one, so a system mustn't make one on every step
  unless it needs it. The chamber's `Rock`, in `src/rules/chamber.h`,
  holds none, and reads the chamber only when it's first asked something,
  for that reason. It finds the stalagmites near a body quickly because
  `layChamber` keeps them in order from left to right.
- The checks run by hand too, from this folder, with paths named from it
  or in full, as in `cmake -D SRC=src -P tests/borders.cmake`. The comment
  at the top of each script says what it takes.
  `borders-from-a-relative-path` shows that a path that isn't full works.
- The check of sizes runs on its planted faults with a limit of 10 lines,
  so that its file too long can still be short. It and the check of test
  files leave out the folders of planted faults, which are never built.
- The contract is the files a brief fixes before a job is done against
  them: the rules' fronts and `systems.h`, the rules' tests with the
  helpers they share, the sound's and the art's fronts, `src/sound/sound.h`
  and `src/art/art.h`, with the tests of what each promises,
  `tests/sound_front_tests.cpp` and `tests/art_front_tests.cpp`, and the
  stored records, though not their fingerprints.
  `tests/contract.txt` lists each one with the SHA-256 hash of its text as
  I last committed it. When a brief changes one, or adds one, the check
  prints each new line for the list, and it goes in place of the old line,
  or of the path written alone, so that the change stands out in the diff.
  The check knows the kinds by their names and places: the fronts and
  `systems.h` in `src/rules`, `tests/rules_*.cpp` and `tests/rules_*.h`,
  `src/sound/sound.h` and `src/art/art.h`, `tests/*_front_tests.cpp`, and
  `tests/records/*.txt`. So a new file of those kinds fails the check
  until it's listed, and the check prints the line to list it by. A file
  of tests that isn't the rules', such as the look's, needs a name that
  doesn't begin with `rules_`, and one that doesn't test a front, such as
  the sound's recipes', a name that doesn't end in `_front_tests.cpp`,
  such as `tests/sound_recipe_tests.cpp`.
- The sound's and the art's fronts are what their builders build behind,
  and the tests of the fronts pin what each promises with no speakers and
  no screen. The sound names each of the design's sounds as a `SoundName`,
  hears each frame as a `Hearing`, which `hearingOf` gathers from the
  flow, turns off and on with `setOn`, and makes one sound alone with
  `soundAlone`, for the sounds tool. The art names each picture the screen
  needs as a `Picture`, and draws one with `drawPicture` at the size the
  look asks for, and each letter of the font with `drawLetter`. So far the
  sound is silent and every picture a plain white box, which the look
  makes into textures as it starts but doesn't draw yet.
- The flow notes the moments only the menus know of, such as a card moved
  or taken, as `Moment`s in `src/flow/flow.h`, and `moments()` hands over
  the last frame's, as `events()` does the run's events. Pausing and the
  sound's switch, the M key, have no screen or key behind them yet, so
  their four moments aren't noted yet, and the save, `src/flow/save.h`,
  which will keep whether the sound is off, isn't written yet.
- `windows-asan` builds the test program with AddressSanitizer, which stops
  it at the first read or write of memory that isn't its own and says where
  in the code it was. The build leaves out Debug's `/RTC1` and links with
  `/INCREMENTAL:NO`, since Visual C++ can't do those with AddressSanitizer
  on, and it copies AddressSanitizer's library,
  `clang_rt.asan_dynamic-x86_64.dll`, next to `tests.exe`, as SDL3.dll is.
- To run only some tests, run the program itself with a doctest filter,
  such as `out\build\windows-debug\tests.exe --test-case="*swoop*"`. A
  comma splits a filter in two, so for a test whose name holds one, filter
  on a part before it, such as `--test-case="At 0 health*"`.
- The rules' tests are in `tests/rules_tests.cpp`, for the run's front,
  its record and its replays, in `tests/rules_dev_tests.cpp`, for the dev
  screen's commands on the run, and in a file for each system, such as
  `tests/rules_pick_tests.cpp`. Those build small worlds by hand with the
  helpers in `tests/rules_worlds.h`, and run one system at a time, as
  `src/rules/systems.h` declares them. The bats' tests are in four files
  and the chamber's in three, such as `tests/rules_bat_swoop_tests.cpp`,
  to keep each under 500 lines, and each set shares helpers of its own, in
  `tests/rules_bat_helpers.h` and `tests/rules_chamber_helpers.h`.
- The words' tests are in `tests/look_words_tests.cpp`. They check every
  number written in figures on an upgrade's card against the number in
  `src/rules/tuning.h` that it describes, as Heavy Pick's 3.6 and 12 are
  `heavyPickDamage` and `pickDamage`. So a job that changes one of those
  numbers, as the balance runs will, changes the card's sentence in
  `src/look/words.h` too, and a card given a new number needs it added to
  `figuresFor` in that test.
- A world built by hand starts in a plain chamber: a round wall 1,050
  pixels out, and no stalagmites or lost cavers, which a test adds with
  `addStalagmite` and `addLostCaver`. The tests measure how far a body is
  from the rock with their own `gapToRock`, never the rules' code, and
  find a walk through a chamber with `findWalk`.
- A world built by hand has no Drip Bats, and its first pair is due at
  0:45, so a step of play in one set later than that brings a pair at
  once. The bats' tests add bats with `addBat` in `tests/rules_worlds.h`,
  which gives each a wait longer than any run, so that its turn comes only
  when a test sets its `turnIn`. `noCrawlers()` stops the rings as well as
  the steady crawlers, but not the bats, and `nothingComes()` stops the
  bats too. `bringRing` brings a ring every time it runs with the clock at
  a ring's time, so a test runs it once for each time on the clock, as play
  does.
- The golden runs are records kept in `tests/records`, each named after
  what it shows, such as `walk_in_circles.txt`, with the fingerprint its
  run must reach in `walk_in_circles.fingerprint` beside it, as 16
  hexadecimal digits. `tests/rules_golden_tests.cpp` replays them all.
  When a record has no fingerprint saved, the test fails and prints the
  fingerprint to save and the file to save it in; save it only once every
  other test passes. The replay tool prints the same fingerprint, as in
  `out\build\windows-debug\replay.exe tests\records\wander.txt`. A job
  that changes play on purpose saves the new fingerprints and says so in
  its report, and one that changes `kGameVersion` in `src/rules/record.h`
  also changes each record's `version` line. A job that shouldn't change
  play leaves them alone.
- A golden run can use the dev screen's calls, as
  `skip_to_the_first_ring.txt` uses a skip to reach the first ring
  without playing two and a half minutes of steps.
- A run hashes its chamber's wall and stalagmites once, as it lays them
  out, and each fingerprint takes in that hash, since nothing in play
  changes them. A job that lets play change them must hash them afresh in
  `Run::fingerprint`.
- The flow takes the numbers its runs play by as well as a seed, so a
  flow test can reach the cards in a few seconds of play with changed
  numbers, as `quickCards()` does. It's in `tests/flow_scripts.h`, with the
  other helpers that the flow's two files of tests share.
- To compile one test file without linking the whole program, as while a
  contract has no code behind it yet, run Ninja on its object, such as
  `ninja -C out/build/windows-debug
  CMakeFiles/tests.dir/tests/rules_pick_tests.cpp.obj`, once
  `cmake --preset windows-debug` has seen any new file.
- The test of the program itself calls `src/app/main.cpp`'s four
  callbacks under SDL's offscreen video driver, so no window shows. SDL
  prints "Installed Vulkan doesn't implement the VK_EXT_headless_surface
  extension" as it starts there, which does no harm. It brings up the dev
  screen and makes its commands, but never saves a record, so that a
  test run leaves no file behind. The test of saving a file beside the
  game makes a folder of its own beside `tests.exe` and clears it away,
  and it prints "Couldn't save ... no/such/folder.txt" on purpose.
- Base's tests hold the answers its sine, cosine, arctangent,
  exponential, noise and random numbers gave on a Windows build, bit for
  bit, and the browser build must give the same ones. Change them only
  when a job changes base's math on purpose, never to make a build that
  differs pass. A check that fails prints its whole table as that build
  gives it.
- doctest prints a `const char*` as a pointer, which shows as `1`, so wrap
  text in `std::string` before putting it in a test's message.
- The tools are built with the game, beside it in each build's folder.
  So far there's `replay.exe` (see "Finding a Bug"), and
  `out\build\windows-release\balance.exe`, `shots.exe` and `sounds.exe`
  will join it. What each one does is under "Testing" in
  `docs/ARCHITECTURE.md`. The tools' code is in `tools`, which the check
  of borders doesn't read, since the tools may use `<cmath>` freely.
- The balance tool plays thousands of runs, so run it from the optimized
  build:

  ```powershell
  cmake --preset windows-release
  cmake --build --preset windows-release
  ```

- The other tools and the bot arrive with the third step under "Dividing
  the Work" in `docs/ARCHITECTURE.md`. The replay tool came early, with
  the dev screen.

## Who Owns What, in Part 3

From Chapter 15 until Chapter 19 merges the work, three builders work at
once: the look builder, the sound builder and the save builder. Each has a
working copy of its own, a git worktree on a branch of its own, and changes
only what this table says it owns. If a job needs a change to anything
else, stop and tell me what, and why, before you make it.

| What | Who owns it |
|---|---|
| `src/look` and `src/art`, and the tests of the look and the art, but for the art's front tests | The look builder |
| `src/sound`, the tests of the sound, but for its front tests, and a new sounds tool in `tools` | The sound builder |
| `src/flow`, `src/app` and the save, `tools/replay.cpp`, and their tests | The save builder |
| Everything else: the rules, the fronts in the contract and their tests, `tests/contract.txt` and the checks in `tests/*.cmake`, `check.cmd`, the CMake files, `third_party`, this file and `docs/` | Me. They're frozen while the three of you work |

- A test file of your own goes in `tests`, named for your part, and never
  ending in `_front_tests.cpp`, which the contract check claims.
- Each of you may add your own test files to the test program's list in
  `CMakeLists.txt`, and nothing else there. Say so in your report.
- Nothing you do may change a run, so no golden run's fingerprint may
  change.
- Put anything you'd add to this file or to `docs/` in your report
  instead, and I'll add it when the work is merged.

## The Code

The game is seven parts. Each is a folder of the same name under `src` and
a static library in CMake, and each may use only the parts in its row:

| Part  | What it does                                | May use                |
|-------|---------------------------------------------|------------------------|
| app   | The program: SDL, the window, devices, save | all the parts          |
| look  | Draws each frame                            | flow, rules, art, base |
| sound | Makes and mixes every sound                 | flow, rules, base      |
| flow  | Screens, presses, the steps and the save    | rules, base            |
| art   | Pictures and the font, drawn into memory    | base                   |
| rules | The run itself                              | base                   |
| base  | Vectors, random numbers, the rules' math    | nothing                |

- Only `app` and `look` may use SDL. The other parts don't link it, so an
  SDL include in one of them fails to build.
- Each part shows the others only its front, the headers named for it
  under "Folders and Build" in `docs/ARCHITECTURE.md`. The rest of its
  files are its own, though the tests may include any of them.
- Include a header by its part's folder, as in `#include "rules/run.h"`,
  even from inside the same part. The check of borders relies on it.
- A part's files may share a header that isn't in its front, as the
  look's do with `look/paint.h`, its colors, measures and ways of drawing.
  The names in such a header go in a namespace of the part's own, as
  `paint` is, so that they can't clash with another part's.
- Each part's library is made from every `.h` and `.cpp` in its folder,
  and the tests from every `.cpp` directly in `tests`, so a new file needs
  no change to `CMakeLists.txt`. The next build picks it up, and the check
  of test files fails on a file of tests anywhere else under `tests`.
- The rules keep the habits under "The Same Run on Every Build" in
  `docs/ARCHITECTURE.md`, so that a run replays the same on every build,
  and so does base. In both, use base's `sine`, `cosine`, `arctangent` and
  `exponential`, from `base/steady.h`, never `<cmath>`'s, and give each
  random draw a statement of its own. The check of borders and habits
  fails otherwise.
- `src/app/main.cpp` uses SDL's main callbacks (`SDL_AppInit`,
  `SDL_AppEvent`, `SDL_AppIterate` and `SDL_AppQuit`) instead of a loop of
  its own, so the browser build can use the same code. It's built into the
  game rather than the app's library, so that the tests can build it again
  without SDL's own main.
