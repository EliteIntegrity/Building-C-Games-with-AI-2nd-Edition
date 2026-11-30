# Standing Orders

These are the rules for anyone working on this game, human or AI. Read them
before every job, then `docs/HANDOFF.md`, as "Where to Read More" says.

## The Project

A deckbuilder in C++20 with SDL3, for Windows and the browser. Visual Studio
2026 is installed, with its CMake and Ninja. In `third_party`, with their
licenses: SDL3's Visual C++ package, `SDL3`; nlohmann/json 3.12.0, one header,
`nlohmann`; SDL3_ttf 3.2.2's package, `SDL3_ttf`, and the font, Roboto Mono,
Light and SemiBold, `RobotoMono`; SDL3_mixer 3.2.4's source, `SDL3_mixer`;
and from Chapter 30, `notices`, the notices of what `SDL3_ttf.dll` carries,
copied from the first build's, as `docs/SHIP.md` says, and Part 6's MIT text.
In `assets`: the sounds and music, as the Sound Engineer and the Composer
delivered them, named as `src/sound/Cues.h` and `src/sound/Mood.h` name them,
and the pictures Codex painted, named as `src/screen/Pictures.h` names them.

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
  before their code, so `.\check.ps1` stops at the first preset's tests.
  It's done when every preset builds, every check but the two test
  programs passes, and the only tests failing wait for the new contract's
  code: its own, and earlier ones it changed or that now check what it
  adds. Check that with the x64 build tools started, as "Building and
  Running" says, and tell me which tests fail, and why:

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
  the shared headers, `docs/DATA.md`, `docs/DOCS.md`, the docs check's own
  tests, `docs/PLATFORM.md`, `docs/WEB.md`, `docs/SAME.md`, `docs/BOT.md`,
  `docs/BALANCE.md`, `docs/JOURNAL.md`, `docs/WORDS.md`, `docs/SHIP.md` and
  the real canvas harness's pixel tests, `tests/canvas/CanvasShapeTests.cpp`,
  and asset tests are too, but not its look tests, a builder's, in
  `CanvasLookTests.cpp`, each held to its hash in `tests/contracts.sha256`,
  which changes only with my OK, along with them.
- Keep the documents true to the code: a part's README lists its files,
  and the docs check writes the map, `docs/MAP.md`, never anyone by hand.
  What the next session needs goes where `docs/DOCS.md` says: a part's
  README, the architecture, the decisions, or here, for a rule or a command.
- End every session by bringing `docs/HANDOFF.md` up to date: what's done,
  under way and next, taking out what's no longer true, not adding to it.

## Code Style

- Braces go on their own lines; types are PascalCase, functions and
  variables camelCase, and private members end with an underscore: `list_`.
- Keep every file to 500 lines or fewer, splitting one that grows past it.

## Where to Read More

1. `docs/HANDOFF.md`, where things stand now.
2. The `README.md` of each part the job touches, in its folder in `src/`:
   what it does, what it may use, where to start reading, and its files.
3. `docs/MAP.md`, a line for each source file, tests' too, to find any other.

As a job needs them: the design, `docs/DESIGN.md`; the parts, how they meet
and how it's tested, `docs/ARCHITECTURE.md`; the decisions,
`docs/DECISIONS.md`; and the rules of the data, the documents, the browser,
its build, what's the same in both, the bot, the balance, with its rounds
and long job, the Field Journal and what a player is told: `docs/DATA.md`,
`docs/DOCS.md`, `docs/PLATFORM.md`, `docs/WEB.md`, `docs/WEB-CHANGES.md`,
`docs/SAME.md`, `docs/BOT.md`, `docs/BALANCE.md`, `docs/balance`,
`docs/LONGJOB.md`, `docs/JOURNAL.md`, `docs/WORDS.md` and `docs/SHIP.md`.

## What Each Part May Use

Each part is a folder in `src/`, with its own namespace and its own CMake
library. Every part may use the C++ standard library, and only this besides:

- `rules`: nothing else. No SDL, no files, no clock, and whole numbers only.
- `content`: the vocabulary and the hash in `rules`, and nlohmann/json.
- `bot`: the Views, Choice and catalog in `rules`, as `docs/BOT.md` says.
- `words`, from Chapter 28: the Views, Choice, Event and catalog in `rules`,
  and no front, as `docs/WORDS.md` says. It holds the words the screens and
  the runner's show both say, and the Field Journal, `docs/JOURNAL.md`; its
  shared headers are `Words.h` and `Journal.h`, and `Naming.h` is its own.
- `platform`: SDL; Emscripten's own headers in its browser side only; and
  from Part 6's review, `windows.h` in its Windows side only, for crash logs.
- `sound`: `platform`, SDL and, from Chapter 20, SDL3_mixer.
- `screen/draw`: `platform`, SDL and SDL_ttf, and nothing from `rules`.
- `screen`: the fronts of a fight and a run, Choice, Event, View and the
  catalog in `rules`; `words`; `screen/draw`; `sound`; `platform` but its
  assets; SDL; the game's `Version.h`.
- `game`: every part.
- `tests`: `rules`, `content`, `bot`, `words`, the screens in `screen`, the
  canvas in `screen/draw`, `Canvas.h`, the sound's shared headers, `Cues.h`,
  `Mood.h`, `Sound.h` and `MixerSound.h`, the platform's `Saves.h`,
  `Assets.h`, `Pointer.h` and `Crash.h`, in `platform/`, the game's
  `Version.h`, and doctest. Tests may read the whole state.
- `tests/canvas`, the real canvas's harness: `screen/draw`, SDL, the tests'
  own files, for the contract's checks of a canvas's text, the list of
  pictures, `screen/Pictures.h`, the assets, `platform/Assets.h`, and doctest.
- `runner`: `rules`, `content`, `bot`, `words` and the game's `Version.h`.

The screen and the bot may read the catalog, since the View carries ids, but
never the fight beyond its View. A word both the screens and the show say is
the words part's, never a copy, and the bot reads no words. Only the drawing
layer and the window draw with SDL, only the platform and the game include
`platform/Browser.h`, and `CheckIncludes.cmake` holds every `#include` to this
list.

## Building and Running

`CMakeLists.txt` builds the game, `Wickdown.exe`; the runner, `runner.exe`;
`tests.exe`; the book's `book_tests.exe`; and the real canvas's harness,
`canvas_tests.exe`. Every warning is an error, `/W4 /WX`, and in the web's
every one Clang gives by default. `CMakePresets.json` builds `windows-debug`,
`windows-release` and `windows-asan`, the Debug build with AddressSanitizer,
with Ninja and Visual C++ for x64, into `out/build/<preset>/`, and `web`.

- **Visual Studio:** open this folder, choose `Windows Debug`, and press F5.
- **Terminal:** start Visual Studio's x64 build tools in each new
  PowerShell, with `-Arch amd64`, or CMake refuses the x86 ones; its
  "vswhere.exe isn't recognized" does no harm. Then, in this folder:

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

For the other builds, use `windows-release` or `windows-asan`, whose programs
start only where the build tools are on the PATH. From Chapter 30, the
release's `Wickdown.exe` reads its files from beside it, as a release made by
`.\tools\release.ps1` has them, as `docs/SHIP.md` says, so it starts from
there, not from its build folder. `.\check.ps1` starts the
build tools, unless this PowerShell has them, and runs each preset's configure,
build and CTest, the web's last, with Emscripten from C:\_tools\emsdk, or says
why the web was left out. It stops at the first step that fails, saying which,
and exits with 1, or with 0 once all have passed, in 19 minutes with the
presets built before. Where scripts won't run:
`powershell -ExecutionPolicy Bypass -File .\check.ps1`.

These are the other commands a job may need, in this folder. A record's
hash is saved in plain ASCII, as here, since `>` writes UTF-16:

```powershell
# Start anything unseen and silent: set these first
$env:SDL_VIDEO_DRIVER = "offscreen"; $env:SDL_AUDIO_DRIVER = "dummy"
# Replay saves, a run's with run, not replay; show a run as a player sees it
$saves = ".\out\build\windows-debug\saves"
.\out\build\windows-debug\runner.exe show $saves\run.txt
.\out\build\windows-debug\runner.exe replay $saves\bats-7.txt
.\out\build\windows-debug\runner.exe events $saves\crawler-7-dev-12.txt
.\out\build\windows-debug\runner.exe replay tests\records\first_fight.txt |
    Set-Content -Encoding ascii tests\records\first_fight.hash
# Make the golden batch again, when the bot or the rules change on purpose
.\out\build\windows-release\runner.exe batch 10 1 out\golden
Copy-Item out\golden\runs.txt tests\batches\seeds-1-10.txt
# and the whole --take limelight run of seed 18190, from Part 5's review
.\out\build\windows-release\runner.exe batch 1 18190 out\limelight `
    --take limelight
Copy-Item out\limelight\runs.txt tests\batches\limelight-18190.txt
# Write the map again after first comments change; the contract's hashes,
# only with my OK, in the same change
cmake -DROOT=. -DWRITE=ON -P tests/CheckDocs.cmake
cmake -DROOT=. -DWRITE=ON -P tests/CheckContracts.cmake
# Make the browser's copies of the pictures again, after any picture changes
python tests/MakeWebPictures.py assets/pictures assets/web/pictures
# Make the release, in out\release, with its report.txt, as docs/SHIP.md says
.\tools\release.ps1
```

## The Checks

CTest runs the three test programs, in Node too in the web preset, and a CMake
script in `tests/` for each standing order a machine can check, as
`Check<name>.cmake`, in the web preset those `WebChecks.cmake` names too, and
`.\check.ps1` runs `CheckBrowser.mjs`. "How It's Tested" in
`docs/ARCHITECTURE.md` says what each holds, and which book tests are marked.
