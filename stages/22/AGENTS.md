# Standing Orders

These are the rules for anyone working on this game, human or AI. Read them
before every job, then `docs/HANDOFF.md`, as "Where to Read More" says.

## The Project

A deckbuilder in C++20 with SDL3, for Windows first and the browser later.
Visual Studio 2026 is installed, with its CMake and Ninja. In
`third_party`, with their licenses: SDL3's Visual C++ package, `SDL3`;
nlohmann/json 3.12.0, one header, `nlohmann`; from Chapter 15, SDL3_ttf
3.2.2's package, `SDL3_ttf`, and the font, Roboto Mono, Light and
SemiBold, `RobotoMono`; and from Chapter 20, SDL3_mixer 3.2.4's source,
`SDL3_mixer`. In `assets`: from Chapter 20 the sounds and music, as the
Sound Engineer and the Composer delivered them, named as
`src/sound/Cues.h` and `src/sound/Mood.h` name them, and from Chapter 21
the pictures Codex painted, named as `src/screen/Pictures.h` names them.

## Rules

- Build with CMake, so Visual Studio can open the folder.
- Don't add or download a library without asking me first.
- Keep code lines to 80 characters, and give every type and function a
  one-sentence comment that says what it's for. Every source file opens
  with a comment that says what it's for, as `docs/DOCS.md` says.
- Don't commit. Tell me what you changed and how to check it, and I'll
  commit once I've looked.
- Before you tell me a job is done, run `.\check.ps1`, which builds every
  preset and runs every check, and don't call it done until that passes.
- A job that writes a contract is the one exception, since its tests come
  before their code, so `.\check.ps1` can't pass: it stops at the first
  preset's tests. That job is done when every preset builds, every check
  but the two test programs passes, and the only tests that fail are
  failing on the new contract, waiting for its code: its own tests, and any
  earlier ones it changed or that now check what it adds. Check that with
  Visual Studio's x64 build tools started, as "Building and Running" says,
  and tell me which tests fail, and why:

  ```powershell
  foreach ($preset in "windows-debug", "windows-release", "windows-asan")
  {
      cmake --preset $preset
      cmake --build --preset $preset
      ctest --preset $preset -E "^(tests|book_tests)$"
  }
  .\out\build\windows-debug\tests.exe
  .\out\build\windows-debug\book_tests.exe
  ```
- Ask before deleting anything you didn't make in this job.
- Shared headers change only with my OK. They're listed under "Where the
  Parts Meet" in `docs/ARCHITECTURE.md`, and by kind in
  `tests/SharedHeaders.cmake`, where a new one goes in its list too.
- No one edits a contract to make it pass. If a contract looks wrong, stop
  and tell me. The contract is more than its tests in `tests/contracts`:
  the shared headers, `docs/DATA.md`, `docs/DOCS.md` and the docs check's
  own tests are part of it too. The contract check holds each of those
  files to its hash in `tests/contracts.sha256`, and that list changes only
  with my OK, along with the change it records.
- Keep the documents true to the code: a part's README lists its files,
  and the docs check writes the map, `docs/MAP.md`, never anyone by hand.
  What the next session will need goes where `docs/DOCS.md` says: a part's
  README, the architecture, the decisions, or this file, for a rule or a
  command.
- End every session by bringing `docs/HANDOFF.md` up to date: what was
  done, what's under way or half done, and what's next, taking out what's
  no longer true rather than adding to it.

## Code Style

- Braces go on their own lines.
- Types are PascalCase. Functions and variables are camelCase.
- Private members end with an underscore, as in `list_`.
- Keep every file to 500 lines or fewer. When one grows past that, split it.

## Where to Read More

1. `docs/HANDOFF.md`, where things stand now.
2. The `README.md` of each part the job touches, in its folder in `src/`:
   what it does, what it may use, where to start reading, and its files.
3. `docs/MAP.md`, a line for each source file, the tests' too, to find any
   other.

As a job needs them: the design, `docs/DESIGN.md`; the parts, how they
meet and how it's tested, `docs/ARCHITECTURE.md`; the decisions and their
reasons, `docs/DECISIONS.md`; the data files' format and rules,
`docs/DATA.md`; and the documents' own rules, `docs/DOCS.md`.

## What Each Part May Use

Each part is a folder in `src/`, with its own namespace and its own CMake
library. Every part may use the C++ standard library, and only this besides:

- `rules`: nothing else. No SDL, no files, no clock, and whole numbers only.
- `content`: the vocabulary and the hash in `rules`, and nlohmann/json.
- `bot`: the View, Choice and catalog in `rules`.
- `platform`: SDL.
- `sound`: `platform`, SDL and, from Chapter 20, SDL3_mixer.
- `screen/draw`: `platform`, SDL and SDL_ttf, and nothing from `rules`.
- `screen`: from `rules`, the fronts of a fight and a run, Choice, Event,
  View and the catalog; `screen/draw`; `sound`; `platform`; and SDL.
- `game`: every part.
- `tests`: `rules`, `content`, `bot`, the screens in `screen`, the canvas in
  `screen/draw`, `Canvas.h`, from Chapter 20 the sound's shared headers,
  `Cues.h`, `Mood.h`, `Sound.h` and `MixerSound.h`, the platform's saves,
  `platform/Saves.h`, and doctest. Tests may read the whole state.
- `tests/canvas`, the real canvas's harness, from Chapter 15: `screen/draw`,
  SDL, the tests' own files, for the contract's checks of a canvas's text,
  from Chapter 21 the list of pictures, `screen/Pictures.h`, and doctest.
- `runner`: `rules`, `content` and `bot`.

The screen and the bot may read the catalog, every card, enemy, find and
discovery, since the View carries ids, but never the fight beyond its
View. Only the drawing layer, and the platform's window, draw with SDL. The
include check holds every `#include` in `src/` and `tests/` to this list.

## Building and Running

`CMakeLists.txt` builds five programs: the game, `Wickdown.exe`; the
runner, `runner.exe`; `tests.exe`, the doctest tests; `book_tests.exe`, the
book's own tests; and `canvas_tests.exe`, the real canvas's harness. Every
warning is an error (`/W4 /WX`). `CMakePresets.json` has three ways to
build, `windows-debug`, `windows-release` and `windows-asan`, the Debug
build with AddressSanitizer, each with Ninja and Visual C++ for x64, into
`out/build/<preset>/`, with the programs at the top of that folder.

- **Visual Studio:** File > Open > Folder, pick this folder, choose
  `Windows Debug` in the configuration list and `Wickdown.exe` as the
  startup item, and press F5.
- **Terminal:** the presets need Visual Studio's x64 build tools on the
  PATH, so start them in each new PowerShell. Started without
  `-Arch amd64`, the developer shell sets up the x86 tools, and CMake
  refuses them. It also says that vswhere.exe isn't recognized, which does
  no harm. Run these in this folder, and the tests after building:

```powershell
$vs = "C:\Program Files\Microsoft Visual Studio\18\Community"
$devShell = "$vs\Common7\Tools\Launch-VsDevShell.ps1"
& $devShell -Arch amd64 -HostArch amd64 -SkipAutomaticLocation
cmake --preset windows-debug
cmake --build --preset windows-debug
.\out\build\windows-debug\Wickdown.exe
.\out\build\windows-debug\runner.exe
ctest --preset windows-debug
```

For the other builds, use `windows-release` or `windows-asan` in the same
commands, and their programs are in that preset's folder. The
AddressSanitizer build's programs start only where the build tools are on
the PATH, and one that finds a bad use of memory stops, saying what kind
it was and where, and CTest fails its test.

Before you tell me a job is done, run `.\check.ps1` in this folder. It
starts the build tools, unless this PowerShell has them, then runs each
preset's workflow in turn, as `cmake --workflow --preset windows-asan` does
for one: configure, build, and CTest. It stops at the first step that
fails, says which preset failed, and exits with 1, and only when every step
of every preset has passed does it say so and exit with 0. It takes ten
minutes or more, six to nine of them the AddressSanitizer build's tests. In
a PowerShell that won't run scripts, run it as
`powershell -ExecutionPolicy Bypass -File .\check.ps1`.

These are the other commands a job may need, in this folder. A record's
hash is saved in plain ASCII, as here, since `>` writes UTF-16:

```powershell
# Start anything unseen and silent: set these first
$env:SDL_VIDEO_DRIVER = "offscreen"
$env:SDL_AUDIO_DRIVER = "dummy"
# Replay saves, and save a record's hash: a run's with run, not replay
$saves = ".\out\build\windows-debug\saves"
.\out\build\windows-debug\runner.exe replay $saves\bats-7.txt
.\out\build\windows-debug\runner.exe events $saves\crawler-7-dev-12.txt
.\out\build\windows-debug\runner.exe replay tests\records\first_fight.txt |
    Set-Content -Encoding ascii tests\records\first_fight.hash
# Write the map of the code again, after any first comment changes
cmake -DROOT=. -DWRITE=ON -P tests/CheckDocs.cmake
# Write the contract's hashes again, only with my OK, in the same change
cmake -DROOT=. -DWRITE=ON -P tests/CheckContracts.cmake
```

## The Checks

CTest runs the three test programs and these checks, the standing orders a
machine can check, each a CMake script in `tests/`:

- `CheckIncludes.cmake`: every `#include` against what its part may use.
- `CheckRunner.cmake`: every record in `tests/records` replays to its hash.
- `CheckLengths.cmake`: no code line over 80 characters, or file over 500.
- `CheckTestFiles.cmake`: every C++ file in `tests/` is in its program.
- `CheckWholeNumbers.cmake`: no `float` or `double` in `src/rules`.
- `CheckDrawing.cmake`: nothing but the drawing layer draws with SDL.
- `CheckViews.cmake`: no screen or game reads past a View, or a file.
- `CheckPictures.cmake`: every picture in `assets/pictures` as ordered.
- `CheckDocs.cmake`: the documents keep the rules in `docs/DOCS.md`, and
  its own tests, `DocsCheckTests.cmake`, keep it to them.
- `CheckContracts.cmake`: no contract file changes without my OK.

Some of the book's tests are marked as expected to fail, or skipped, where
our rules chose otherwise, as `docs/ARCHITECTURE.md` says under "How It's
Tested".
