# Standing Orders

These are the rules for anyone working on this game, human or AI. Read them
before every job.

## The Project

A deckbuilder in C++20 with SDL3, for Windows first and the browser later.
Visual Studio 2026 is installed, with its CMake and Ninja. SDL3's Visual C++
package is in `third_party/SDL3`.

## Rules

- Build with CMake, so Visual Studio can open the folder.
- Don't add or download a library without asking me first.
- Keep code lines to 80 characters, and give every type and function a
  one-sentence comment that says what it's for.
- Don't commit. Tell me what you changed and how to check it, and I'll
  commit once I've looked.
- Ask before deleting anything you didn't make in this job.
- Shared headers change only with my OK. They're listed in
  `docs/ARCHITECTURE.md`, under "Where the Parts Meet".
- No one edits a contract to make it pass. If a contract looks wrong, stop
  and tell me.
- When you learn something the next session will need, such as how to build
  the game, add it to this file.

## Code Style

- Braces go on their own lines.
- Types are PascalCase. Functions and variables are camelCase.
- Private members end with an underscore, as in `light_`.
- Keep every file under 500 lines. When one grows past that, split it.

## How the Code Is Laid Out

The design is in `docs/DESIGN.md`. The map of the code is in
`docs/ARCHITECTURE.md`, and the decisions behind it, with their reasons, are
in `docs/DECISIONS.md`.

Each part is a folder in `src/`, with its own namespace and its own CMake
library. Every part may use the C++ standard library, and only this besides:

- `rules`: nothing else. No SDL, no files, no clock, and whole numbers only.
- `content`: the vocabulary in `rules`, and nlohmann/json.
- `bot`: the View, Choice and catalog in `rules`.
- `platform`: SDL.
- `sound`: `platform` and SDL.
- `screen/draw`: `platform`, SDL and SDL_ttf, and nothing from `rules`.
- `screen`: from `rules`, the fronts of a fight and a run, Choice, Event,
  View and the catalog; `screen/draw`; `sound`; `platform`; and SDL.
- `game`: every part.
- `tests`: `rules`, `content`, `bot` and doctest. Tests may read the whole
  state.
- `runner`: `rules`, `content` and `bot`.

The catalog is every card, enemy, find and discovery, as `content` loaded
them. The screen and the bot may read it: the View carries ids, and anything
printed on a card or known about an enemy comes from the catalog. What's off
limits is the fight beyond its View.

The include check, `tests/CheckIncludes.cmake`, checks every `#include` in
`src/` and `tests/` against this list, and CTest runs it with the tests. It
also lists the shared headers in `rules` by kind, so a new shared header
goes in its list there too.

## Building and Running

`CMakeLists.txt` builds four programs: the game, `Wickdown.exe`;
`runner.exe`, which plays a fight without a window and prints every event,
or replays a record; `tests.exe`, the doctest tests; and `book_tests.exe`,
the book's own Chapter 6 and 7 tests. Those are in `tests/book`, copied
from the book's repository and changed only where our contract names
things differently or chose another convention. It copies `SDL3.dll` next
to the game after each build. Every warning is an error (`/W4 /WX`).

`CMakePresets.json` holds the two ways to build, `windows-debug` and
`windows-release`, so Visual Studio and the terminal build the same way:
with Ninja and Visual C++, for x64, because the SDL3 package holds x64
libraries only. Each preset builds into `out/build/<preset>/`, with the
programs at the top of that folder.

- **Visual Studio:** File > Open > Folder, pick this folder, choose
  `Windows Debug` in the configuration list and `Wickdown.exe` as the
  startup item, and press F5.
- **Terminal:** the presets need Visual Studio's x64 build tools on the
  PATH, so start them in each new PowerShell. Started without
  `-Arch amd64`, the developer shell sets up the x86 tools, and CMake
  refuses them. It also says `'vswhere.exe' is not recognized`, which does
  no harm. Run these in this folder:

```powershell
$vs = "C:\Program Files\Microsoft Visual Studio\18\Community"
$devShell = "$vs\Common7\Tools\Launch-VsDevShell.ps1"
& $devShell -Arch amd64 -HostArch amd64 -SkipAutomaticLocation
cmake --preset windows-debug
cmake --build --preset windows-debug
.\out\build\windows-debug\Wickdown.exe
.\out\build\windows-debug\runner.exe
```

Run the tests in the same PowerShell after building, and before you tell me
a job is done. CTest runs `tests.exe`, `book_tests.exe` and the include
check:

```powershell
ctest --preset windows-debug
```

One of the book's Chapter 7 tests, "The View hides the draw pile's order",
is marked `expected_failures(1)`: it expects the View's draw pile sorted by
card id, and ours sorts it by number. CTest passes while it fails once, and
reports it if it ever fails more or less than once.

For a Release build, use `windows-release` in the same commands. Its
programs are in `out\build\windows-release\`.

To start the game unseen and silent, with no window and no sound, set these
in the same PowerShell first. SDL then draws with its software renderer:

```powershell
$env:SDL_VIDEO_DRIVER = "offscreen"
$env:SDL_AUDIO_DRIVER = "dummy"
```

## Records and Hashes

When a fight ends, the game saves its record in a `saves` folder next to
`Wickdown.exe`, in a file named after the fight's seed, such as
`out\build\windows-debug\saves\7.txt`. The game and the runner both make
the fight from `rules::starterFight()`, so the runner can replay any record
the game saves, and it prints the fight's final hash, as 16 hexadecimal
digits:

```powershell
.\out\build\windows-debug\runner.exe replay tests\records\first_fight.txt
```

The golden record's hash is in `tests/records/first_fight.hash`. When the
rules change on purpose, `RULES_VERSION` goes up, and the record is made
again before its hash. Save the hash with the runner, in plain ASCII,
because Windows PowerShell's `>` writes UTF-16, which the tests can't read:

```powershell
.\out\build\windows-debug\runner.exe replay tests\records\first_fight.txt |
    Set-Content -Encoding ascii tests\records\first_fight.hash
```

The book's Chapter 7 test keeps its own golden record in
`tests/book/records`, apart from ours: our first fight from seed 42, which
that test played and saved the first time it ran, with the hash in decimal,
as the book's test writes it. When `RULES_VERSION` goes up, delete both
files there and run `book_tests.exe` once to make them again.
