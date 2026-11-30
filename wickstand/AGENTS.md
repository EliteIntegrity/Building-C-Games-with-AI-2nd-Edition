# Standing Orders

These are the rules for anyone working on this game, human or AI. Read them
before every job. They hold the rules, the commands and where to read more.
What each part does, and what to know before changing it, is in the part's
own README.

## The Project

A real-time survivors-like in C++20 with SDL3, for Windows first and the
browser later. Visual Studio 2026 is installed, with its CMake and Ninja.
SDL3's Visual C++ package is in `third_party/SDL3`, and the doctest test
library is in `third_party/doctest`.

## Where to Read

- `docs/HANDOFF.md`, first, in a new session: what the game is, how to
  build and test it, what matters most here, where it stands and what's
  left.
- `docs/DESIGN.md`: what the game is, with its rules and its numbers. Read
  it before any job on the game.
- `docs/ARCHITECTURE.md`: how the code is built, part by part, and how it's
  tested. Read it before any job on the code. The decisions behind it, with
  their reasons, are in `docs/DECISIONS.md`.
- `src/<part>/README.md`, such as `src/rules/README.md`: what the part
  does, its files, what it may use, where to start reading it, and what to
  know before changing it. Read the README of every part a job touches.
  The bot, which isn't a part, has one too, `tools/bot/README.md`.
- `docs/MAP.md`: every file of code, folder by folder, with the first
  paragraph of its first comment, which says what the file is for.

## Rules

- Build with CMake, so Visual Studio can open the folder.
- Don't add or download a library without asking me first.
- Keep code lines to 80 characters and files to 500 lines, and give every
  type and function a one-sentence comment that says what it's for.
- Begin every file of code with a comment whose first paragraph says what
  the file is for, and name every file of a part in the part's README.
  After adding, moving or removing a file, or changing a first comment,
  make `docs/MAP.md` again (see "The Map"). Never edit the map by hand.
- Change the contract's files, which `tests/contract.txt` lists, only when
  a brief says to, and then change their lines in that list as well.
- A job that changes play on purpose saves the golden runs' new
  fingerprints and says so in its report. A job that shouldn't change play
  leaves them alone, and their passing proves it didn't.
- A change to the rules or the tuning that can change a replay changes the
  game's version, `kGameVersion`, too, so that an older record is refused
  with its clear message, never replayed under rules it wasn't made with.
- Before you tell me a job is done, run `.\check.cmd` from this folder (see
  "The One Command"). A job isn't done until it ends by saying that every
  check passed.
- Don't commit. Tell me what you changed and how to check it, and I'll
  commit once I've looked.
- Ask before deleting anything you didn't make in this job.
- When you learn something the next session will need, write it down where
  it belongs: in a part's README if it's about that part, or here if it's a
  rule, a command or about the whole game.
- End every session by bringing `docs/HANDOFF.md` up to date, so that it
  says where the game stands and what's left.

## Building and Running

- There are three Windows builds, named in `CMakePresets.json`:
  `windows-debug`, for playing and testing; `windows-release`, which is
  optimized; and
  `windows-asan`, which builds only the tests and the replay tool, in
  Debug, with AddressSanitizer. All use Ninja and Visual C++ for x64, and
  each builds in its own folder under `out/build`. Each also has a workflow
  preset of the same name, which configures it, builds it and runs CTest
  with it in one go, stopping if a step fails, such as
  `cmake --workflow --preset windows-asan`. A new configure preset needs a
  workflow preset of its name too, or the one command fails.
- The fourth build, `web`, is for the browser, made with Emscripten 7.0.0
  from `C:\_tools\emsdk`, optimized. It makes the game's page in
  `out\build\web\Wickstand`, and the tests and the replay tool for Node.
  It's listed only once Emscripten's tools are set up, which `check.cmd`
  does itself (see "The One Command"). To build it alone, in a Command
  Prompt, from this folder:

  ```bat
  call "C:\Program Files\Microsoft Visual Studio\18\Community\Common7\Tools\VsDevCmd.bat" -arch=amd64 -host_arch=amd64
  call C:\_tools\emsdk\emsdk_env.bat
  cmake --workflow --preset web
  ```

  The preset, and every compile and link however it's run, sets
  `EM_FROZEN_CACHE=1`, so that Emscripten only reads its cache in
  `C:\_tools`, which is shared and never changed. `emsdk_env.bat` itself
  writes a file there for a moment, and deletes it. Decision 27 in
  `docs/DECISIONS.md` says what the web build does and why.
- To play the web build, serve `out\build\web\Wickstand` from a local web
  server and open its address: a browser won't run WebAssembly from a
  file. Any server that sends `.wasm` as `application/wasm` will do.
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
- `windows-release` builds each program with Visual C++'s runtime inside
  it (`/MT`), so the shipped game needs nothing installed but Windows;
  Debug builds, `windows-asan`'s too, keep the runtime's DLLs
  (decision 37).
- The release is one script, `release.cmd`, run from this folder as
  `.\release.cmd`. It sets up the tools as `check.cmd` does, by
  `tools\tools.cmd`, builds `windows-release` and `web`, makes
  `out\release\Wickstand-0.6.0-windows` and `Wickstand-0.6.0-web`, each
  with the game, a `LICENSES.txt` and a players' `README.txt`, by
  `tools\release\release.cmake`, and checks them by `tests\release.cmake`.
  The notices come only from this computer's own copies: SDL's package in
  `third_party`, and the SDL source and Emscripten's own files in
  `C:\_tools\emsdk`, which it only reads. It needs Emscripten, since the
  release is the web's too. The players' READMEs are in `tools\release`,
  and a new part that ships, such as a library, needs its notice added
  to `release.cmake` and its approved hash to `tests/release/notices.txt`,
  which the check prints for a notice whose text differs, to put in place
  of the old line once the text has been read (decisions 37 and 38). Each
  notice says which copy it was read from.
- Every warning is an error (`/W4 /WX`), so a build with a warning fails.
  Fix the warning rather than turning it off.
- SDL3's package has x64 libraries only, so always build for x64.
- The `build` folder from before the presets holds the design session's
  files, including `build/design-check/bot.cpp`, which the bot will borrow
  from. Leave it alone.
- To run the game without showing a window or making a sound, set
  `SDL_VIDEO_DRIVER=offscreen` and `SDL_AUDIO_DRIVER=dummy`. Nothing can
  press Escape then, so stop the process yourself once it has run for a
  few seconds.
- To run the game without touching the player's save, in
  `%APPDATA%\Wickstand\Wickstand`, give it a folder of its own, as in
  `.\Wickstand.exe --save-folder C:\Temp\wickstand-save`, as the tests do.
  `src/app/README.md` says how the save is written and set aside.
- To try on Windows what a browser allows, give the game `--as-browser`:
  it can't quit, plays no sound until the first key or click, which does
  nothing more, and the dev screen hands a record over as a download,
  which on Windows goes in the Downloads folder, or the one named after
  `--downloads-folder`. The save is still kept in files. What the browser
  changes is decisions 26 and 28 in `docs/DECISIONS.md`.
- In play, Esc or P pauses, even over the cards, and on the pause screen
  Esc quits, Enter or P goes on and R starts again. On the title and after
  a run has ended, Esc quits. M turns the sound off or on from any screen
  but the dev screen. `src/flow/README.md` has the rest.

## Finding a Bug

- An error the game didn't expect leaves a crash log, `crash.txt`, in the
  saves folder, with the version, the seed, what the game was doing, what
  went wrong in one of the game's own phrases, never the error's own
  words, and the run's record to its last finished call, which the flow
  keeps ready after every call, and on Windows so does a fault. It ends
  with "the crash log is whole", and the replay tool refuses one without.
  The next start renames it `crash-1.txt`, or the next free number, and
  its title says where it is. `.\replay.exe crash-1.txt` plays its record
  to its last finished call, as it does any record, `--seconds` and
  `--tally` too. In a browser, an error isn't caught, so the game stops
  with no crash log, and its page says so (decisions 37 and 38).
  `src/app/README.md` says the rest.
- F1 brings up the dev screen, which is for us, not the player, and takes
  it down again, as Esc does. It holds the run, shows its seed, steps,
  clock and fingerprint, and can set the caver's health, give an upgrade,
  skip the clock ahead and save the record so far. Each of its commands is
  a call on the run, so the record keeps it and a replay makes it again.
  `src/flow/README.md` says how to work it.
- A saved record goes in a `records` folder beside the game's program,
  such as `out\build\windows-debug\records\seed-7-step-18001-call-240.txt`,
  named after its seed and how many steps and calls it holds. In a
  browser, which has no such folder, the dev screen's Save hands it to the
  player as a download instead, by the same name, and the replay tool
  replays it on Windows like any other.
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
  another, by running its workflow, so every check runs with every build.
  It sets up Visual Studio's tools for x64 itself, so no line is needed
  first. In a Command Prompt, it's just `check`, or `.\check` where the
  shell doesn't look in its own folder for commands, as one with
  `NoDefaultCurrentDirectoryInExePath` set doesn't.
- It sets up the tools by `tools\tools.cmd`, which `release.cmd` shares.
- It sets up Emscripten's tools itself too, from `C:\_tools\emsdk`, or the
  folder `WICKSTAND_EMSDK` names, so the `web` preset is listed and built
  last, after the Windows ones, and the check ends with "all 4 presets
  built". It reads the Node and Python to use from Emscripten's own
  config file, `.emscripten`, and never runs `emsdk_env.bat`, which writes
  a file in `C:\_tools`. A shell that has Emscripten set up already keeps
  its own. With no Emscripten there at all, it says so as it starts and as
  it ends, and builds the three Windows presets. An Emscripten that's
  there, by `emsdk.bat`, `.emscripten` or `upstream\emscripten`, but
  lacks `emcc.exe`, its config file, or the Node or Python the config
  names, fails at once, saying what it lacks. With Emscripten set up and
  no web preset listed, it fails.
- Once every preset has passed, it makes the release with `release.cmd`,
  which builds nothing new then, and checks it: the Windows folder,
  copied away from the project, started unseen and silent, must reach its
  title and play on until stopped, with only Windows' own folders on its
  PATH, needing no DLL but Windows' own and its own, by what `dumpbin`
  reads, which must read both, and leave no crash log; every notice must
  be word for word as approved; and the web folder's page, script and
  WebAssembly must each be the one the web build made. It then runs
  that check on planted faults, which it must find, and on folders that
  hold nothing, where it must fail, and says "the release is made and
  checked, in out\release". With no Emscripten, there's no release, and
  it says so as it ends.
- It stops at the first step that fails, whether a configure, a build, a
  run of CTest or the release, says which failed, and exits with 1, so a
  failed build can't pass for a good one. Only when everything has passed
  does it end with "all 4 presets built, and every check passed with
  each", or "all 3" where there's no Emscripten, and exit with 0.
- With the builds up to date it takes about a minute, the web's tests in
  Node and its links among it, and after a clean checkout several more.
- It's a batch file, not a PowerShell script, because Windows doesn't let
  PowerShell run scripts until told it may. Batch files keep Windows line
  endings, as `.gitattributes` says, since the Command Prompt can lose its
  place in one with Unix line endings.
- Inside it, every failure leaves by `goto failed`, and a step fails by
  any exit code but 0, for the reasons its comments give. After changing
  it, make it fail on purpose, as with a file that doesn't compile and a
  line that's too long, and see that it exits with 1.

## Testing

- The tests are one program, `tests`, built with the game, using doctest.
  After a build, run everything CTest runs from the same PowerShell window
  with `ctest --preset windows-debug`. The whole run takes about 27
  seconds in Debug, as measured on November 28, 13 in Release and 48
  with AddressSanitizer.
- To run only some tests, run the program itself with a doctest filter,
  such as `out\build\windows-debug\tests.exe --test-case="*swoop*"`. A
  comma splits a filter in two, so for a test whose name holds one, filter
  on a part before it, such as `--test-case="At 0 health*"`.
- To compile one test file without linking the whole program, as while a
  contract has no code behind it yet, run Ninja on its object, such as
  `ninja -C out/build/windows-debug
  CMakeFiles/tests.dir/tests/rules_pick_tests.cpp.obj`, once
  `cmake --preset windows-debug` has seen any new file.
- Each part's README says where its tests are and what its test helpers
  do. A file of tests goes directly in `tests`, where the build finds it,
  and the check of test files fails on one anywhere else under `tests`.
- Beside the tests, CTest runs the check of the replay tool, `replay`, in
  `tests/replay.cmake`, which replays every golden run with `replay.exe`,
  and five checks of the files themselves, each a CMake script in `tests`:
  - `borders`, in `tests/borders.cmake`, which fails when an `#include`
    under `src` crosses the parts table or reaches past a part's front, or
    when the rules or base break a habit that keeps runs the same on every
    build, and, given the bot's folder, when the bot's rules could see
    more than the screen shows, or have a chance or a clock of their own
    (see `tools/bot/README.md`);
  - `sizes`, in `tests/sizes.cmake`, which fails on a line of code over 80
    characters or a file of code over 500 lines anywhere in the game but
    `third_party`, what builds make and the checks' planted faults;
  - `test-files`, in `tests/test_files.cmake`, which fails on any file of
    C++ under `tests` that holds a doctest test case the test program
    doesn't list;
  - `contract`, in `tests/contract.cmake`, which fails when a file listed
    in `tests/contract.txt` is missing or no longer has the hash listed
    with it, and when a file of the contract's kinds isn't listed at all;
  - `map`, in `tests/map.cmake`, which fails when `docs/MAP.md` isn't the
    map the files' first comments make, when a file of code has no first
    comment, and when a part has no README or its README doesn't name one
    of its files. It reads C++'s, CMake's, batch files' and web pages'
    comments.

  In the `web` build, CTest also runs `same-run-release` and
  `same-run-debug`, in `tests/same_run.cmake`, which replay every golden
  run a second at a time with the web's replay tool in Node and with
  `windows-release`'s or `windows-debug`'s, which `check.cmd` builds first,
  and fail at the first second where any fingerprint differs. The web
  build also runs `page`, in
  `tests/page.cmake`, which runs the game's page's own script in Node
  against stand-ins for its note and canvas, and fails unless the note
  hides once the game starts, stays hidden at another script's error,
  such as an add-on's, and says the game stopped and that reloading plays
  again when its WebAssembly traps in a frame or its script throws, and
  that it couldn't start at a trap before it has; it runs on a planted
  fault, as `page-finds-faults`, and on nothing, as
  `page-fails-on-nothing`. Both the same run's check and
  the check of the replay tool read what a tool printed by
  `tests/seconds.cmake`, so that two tools printing nothing, or the same
  few lines, can't agree, and the same run's check refuses one tool given
  twice, as `same-run-finds-one-tool-twice` shows.

  Each also runs on planted faults, as `borders-finds-faults` and so on,
  in a folder of its name under `tests`, and passes only if it finds
  exactly the faults in the `expected.txt` there. And each runs on nothing,
  as `borders-fails-on-nothing` and so on, which pass only if it fails,
  since a check that passes on nothing is telling a lie. The check of
  borders also runs on no bot, as `borders-fails-on-no-bot`. And in every
  build but `windows-asan`, CTest has the batch tool play the bot's frozen
  run afresh, as `batch`, in `tests/batch.cmake`, which fails unless its
  summary, its record and the record's fingerprint are those frozen in
  `tests/batch/frozen`, and which also runs on a planted folder, as
  `batch-finds-faults`, and on nothing. The long job's check runs on a
  whole job, on planted faults and on nothing, as `longjob-check` and so
  on, by Windows PowerShell. The comment at the top of each script says
  what it takes,
  and each runs by hand too, from this folder, as in
  `cmake -D SRC=src -D BOT=tools/bot -P tests/borders.cmake`.
- Base's guard against fast math, `src/base/exact.h`, is tried in every
  build: CTest builds `tests/exact/trial.cpp` once with each setting the
  guard must refuse, as `exact-finds-fp-fast` and so on, which pass only
  if the build fails, and fails by a guard's own words, as
  `tests/exact/refused.cmake` sees, and once with the strictest exact
  setting, as `exact-allows-...`, which must build. In the `web` build,
  every compile and link runs through `tests/exact.cmake`, CMake's
  launcher there, which refuses a command given any setting of fast math,
  as Emscripten would really receive it, `EMCC_CFLAGS` and all, before
  running it with `EM_FROZEN_CACHE=1`. `exact-finds-ffp-model-fast`,
  `exact-finds-ffp-contract-fast` and `exact-finds-emcc-cflags` try it on
  what no macro names.
- The contract is the files a brief fixes before a job is done against
  them: the rules' fronts and `systems.h`, the rules' tests with the
  helpers they share, the sound's and the art's fronts with the tests of
  what each promises, and the stored records, though not their
  fingerprints. `tests/contract.txt` lists each one with the SHA-256 hash
  of its text as I last committed it. When a brief changes one, or adds
  one, the check prints each new line for the list, and it goes in place
  of the old line, or of the path written alone, so that the change stands
  out in the diff. The check knows the kinds by their names and places:
  the fronts and `systems.h` in `src/rules`, `tests/rules_*.cpp` and
  `tests/rules_*.h`, `src/sound/sound.h` and `src/art/art.h`,
  `tests/*_front_tests.cpp`, and `tests/records/*.txt`. So a file of tests
  that isn't the rules' needs a name that doesn't begin with `rules_`, and
  one that doesn't test a front a name that doesn't end in
  `_front_tests.cpp`, such as `tests/sound_recipe_tests.cpp`.
- The golden runs are records kept in `tests/records`, each with the
  fingerprint its run must reach saved beside it. A record with no
  fingerprint saved fails, printing the fingerprint to save; save it only
  once every other test passes. A job that changes `kGameVersion`, in
  `src/rules/record.h`, also changes each record's `version` line, and
  those of the replay check's planted records in `tests/replay/records`
  and of the same run's in `tests/same_run/records`, but never the record
  in `tests/old_records`, which was made under 0.4.0 and is kept as it
  was, so that a test can show the replay tool refusing it.
  `src/rules/README.md` says more.
- Base's tests hold the answers its math and random numbers gave on a
  Windows build, bit for bit, and the browser build must give the same
  ones. Change them only when a job changes base's math on purpose, never
  to make a build that differs pass.
- Most of the tests' time goes on whole runs, tens of thousands of steps,
  and Debug runs the rules several times slower than Release, so keep a
  step's work small (see `src/rules/README.md`).
- `windows-asan` builds the test program with AddressSanitizer, which stops
  it at the first read or write of memory that isn't its own and says where
  in the code it was. The build leaves out Debug's `/RTC1` and links with
  `/INCREMENTAL:NO`, since Visual C++ can't do those with AddressSanitizer
  on, and copies `clang_rt.asan_dynamic-x86_64.dll` next to `tests.exe`.
- Some tests print on purpose: SDL's "Installed Vulkan doesn't implement
  the VK_EXT_headless_surface extension" under its offscreen driver,
  "Couldn't save ... no/such/folder.txt", messages that begin "The
  save at", and "What the browser keeps for ... couldn't be read". So
  does the program's log: "Wickstand 0.6.0 starts" and "Wickstand 0.6.0
  drew its title", "Wickstand 0.6.0 stopped on an error it didn't expect,
  during a frame, which said: lost in D:/Projects/Secret Plans/deep", and
  the same during a press, and "The last session stopped on an error",
  and the four child processes of `tests/app_fault_tests.cpp` print the
  game's start as they fault. None of them is a failure.
- doctest prints a `const char*` as a pointer, which shows as `1`, so wrap
  text in `std::string` before putting it in a test's message.
- In the `web` build, CTest runs `tests.js` and `replay.js` in Emscripten's
  Node, the tests keeping their files in memory, with the golden runs
  packed in at `/wickstand/tests/records`, where their source files look.
  The checks' scripts run the two programs through the `tests.cmd` and
  `replay.cmd` beside them, which start Node.
- Every test case runs on every build, expecting only what its device
  allows. A test that can't apply somewhere is skipped there with
  `doctest::skip`, decided by what the device allows, never by the
  compiler's name: the six tests of the replay tool, where one program
  can't start another (`WICKSTAND_STARTS_PROGRAMS`, from
  `CMakeLists.txt`); the four of a real fault, in
  `tests/app_fault_tests.cpp`, which start the test program again as a
  child, given `--fault-child`, there too, and under AddressSanitizer,
  which takes every fault for itself, so `windows-asan` skips them; the
  tests of a batch's crash and the program's two of its crash log, where
  a throw can't be caught (`WICKSTAND_CATCHES_THROWS`); and the whoosh's
  exact samples, where the math library's sines and powers aren't those
  they were taken with. So Node runs the same test cases as Windows and
  skips fourteen, and
  doctest's summary says so. CTest runs the replay tool itself in every
  build, Node's too, as `replay-refuses-an-old-record`,
  `replay-tally-refuses-an-old-record` and `replay-tallies`, which read
  what it prints, and the batch tool as `batch` (below). A test of the
  program reads the app's `kThisDevice`, in `src/app/devices.h`, to know
  what to expect, as whether Escape quits from the pause screen.

## The Map

`docs/MAP.md` names every file of code, each with the first paragraph of
its first comment. `tests/map.cmake` makes it, and the check `map` fails
when it and the files disagree. After adding, moving or removing a file, or
changing a first comment, make it again from this folder, in a window with
Visual Studio's tools set up as under "Building and Running":

```powershell
cmake -D TOP=. -D WRITE=ON -P tests/map.cmake
```

A first comment is the comment at the very top of a file, after only a
batch file's `@echo off`, and its first paragraph runs to its first line
that holds the comment's mark alone. So keep that paragraph a whole thought
on its own, and put an example, such as how to run a tool, in a paragraph
after it.

## The Tools

The tools are in `tools`, built with the game beside it in each build's
folder, and never shipped. The check of borders doesn't read them, since
they may use `<cmath>` freely, but for the bot's folder, `tools/bot`, which
it holds to what the screen shows and to the rules' habits. What each does is under "Testing" in
`docs/ARCHITECTURE.md`, and how to run it is in the comment at its top.

- `replay.exe` replays a record (see "Finding a Bug"), or a crash log's
  record, to the moment before its error. Its tests, in
  `tests/replay_tool_tests.cpp`, run it on records of other versions,
  which it must refuse with a message saying so, and on one of this
  version, which it must replay. `.\replay.exe --tally <record>...`
  measures records as a person's runs are measured: how each ended and
  when, the damage a minute, the share each kind of creature dealt, the
  swoops hit and dodged and the creatures felled a minute, and with
  several, all of them together, as the bats' aim is read (decision 34).
  The tally is `tools/tally.h`, which the tests build too, in
  `tests/tally_tests.cpp`.
- `sounds.exe` writes each of the game's sounds alone to a WAV file, to
  listen to without playing (see `src/sound/README.md`). It's built in
  Debug and Release, but not in `windows-asan`.
- The bot, in `tools/bot`, is a library the tests and the tools share: a
  player in code, given only what the screen shows, that plays through
  the flow. `tools/bot/README.md` says what it sees and what its rules
  are.
- `batch.exe` has the bot play a number of runs from a first seed, and
  writes a summary, a line for each run, and each run's record, as in
  `.\batch.exe --runs 100 --first 1 --out C:\Temp\batch`. It can lean
  the bot toward an upgrade or away from one, with `--take` or `--shun`,
  or play by standing still or walking by chance instead, with
  `--player still` or `chance`, and take the cards at random rather than
  by the bot's rules, with `--cards random`, as the design's aim for
  winning has it. Run it from `windows-release`, where a
  ten-minute run takes about four seconds, or in Node, as
  `out\build\web\batch.cmd`. It isn't built in `windows-asan`. To play
  more at once, run several, each with its own `--first` and `--out`.
  `--about` prints the game's version and the upgrades' names. CTest's
  `batch`, in `tests/batch.cmake`, has every build's batch tool play the
  bot's frozen run of seed 64 afresh and checks its summary, its record
  and the record's fingerprint against `tests/batch/frozen`; a change
  that changes the bot's play on purpose freezes it again, as the top of
  that script says, and says so in its report.
- The long job, `tools\longjob.cmd`, plays the balance runs' batches,
  each over 1,000 seeds, in parts of 100, on all but two of the processors
  at low priority, with no window and no sound, carries on after a stop,
  and checks every part and every batch before printing its table, as
  `docs/LONGJOB.md` says. `tools\longjob.cmd -Seeds 20 -Part 10 -Out
  <folder>` tries it, and `tools\longjob.cmd -Check -Out <folder>` checks
  a job's folder, reading only.
- `balance.exe` and `shots.exe` are still to come, with the third step
  under "Dividing the Work" in `docs/ARCHITECTURE.md`. Run the balance
  tool from `windows-release`, since it plays thousands of runs. Until
  the shots tool comes, `src/look/README.md` says how to take a picture
  of the game unseen.

## The Code

The game is seven parts. Each is a folder of the same name under `src` and
a static library in CMake, with a README of its own, and each may use only
the parts in its row:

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
- Only `app` may use Emscripten's headers, and only under
  `#ifdef __EMSCRIPTEN__`, for what the browser does differently. The
  check of borders fails on one anywhere else. What the device allows is
  a `Device`, from `flow/device.h`, which only the app fills in, so the
  other parts never ask which computer they're on.
- Each part shows the others only its front, the headers named in its
  README and under "Folders and Build" in `docs/ARCHITECTURE.md`. The rest
  of its files are its own, though the tests may include any of them.
- Include a header by its part's folder, as in `#include "rules/run.h"`,
  even from inside the same part. The check of borders relies on it.
- A part's files may share a header that isn't in its front, as the
  look's do with `look/paint.h`. The names in such a header go in a
  namespace of the part's own, as `paint` is, so that they can't clash with
  another part's.
- Each part's library is made from every `.h` and `.cpp` in its folder,
  and the tests from every `.cpp` directly in `tests`, so a new file needs
  no change to `CMakeLists.txt`. The next build picks it up.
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
