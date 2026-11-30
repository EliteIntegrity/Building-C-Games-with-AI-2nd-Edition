# Standing Orders

These are the rules for anyone working on this game, human or AI. Read them
before every job.

## The Project

A deckbuilder in C++20 with SDL3, for Windows first and the browser later.
Visual Studio 2026 is installed, with its CMake and Ninja. SDL3's Visual C++
package is in `third_party/SDL3`, and nlohmann/json 3.12.0, one header, is
in `third_party/nlohmann`.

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
in `docs/DECISIONS.md`. The data files in `data/`, and every rule `content`
checks them against, are in `docs/DATA.md`.

Each part is a folder in `src/`, with its own namespace and its own CMake
library. Every part may use the C++ standard library, and only this besides:

- `rules`: nothing else. No SDL, no files, no clock, and whole numbers only.
- `content`: the vocabulary and the hash in `rules`, and nlohmann/json.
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

A fight's rules are spread over a few of the rules' own files, so each rule
is in one place. `FightSteps.cpp` has the turns and the steps they're made
of, `FightEffects.cpp` what each effect does, calling enemies in among
them, `Moments.cpp` whose triggers act at each moment, and in what order,
and `Plans.cpp` how each enemy plans its move as the hero's turn starts:
its rules, its pattern and its chances. Each moment comes from one place in
the steps, which `Moments.cpp` lists. `StatusRules.cpp` has what each
status does to a hit or a Guard and how it changes as a turn ends, and
`PerkRules.cpp` what each perk changes, the Dark's extra damage included.
`Amounts.cpp` puts them together into what a hit or a Guard comes to, for
the steps and for the numbers the intentions show. `Describe.cpp` writes a
fight as text, for `describe()` and the hash, and writes Chapter 11's things
only when a fight has them, and an enemy's plan and its rules used only
while it has them, so the golden records keep their hashes.

An enemy called into a fight is added to the end of `FightState::enemies`,
which can move every enemy in memory. So the steps find an enemy by its
place each time, and never keep a reference to one across anything that
could call one in.

## Building and Running

`CMakeLists.txt` builds four programs: the game, `Wickdown.exe`;
`runner.exe`, which plays a fight without a window and prints every event,
or replays a saved fight; `tests.exe`, the doctest tests; and `book_tests.exe`,
the book's own Chapter 6, 7, 8, 11 and 12 tests. Those are in `tests/book`,
copied from the book's repository and changed only where our contract names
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
a job is done. CTest runs `tests.exe`, `book_tests.exe`, the include check,
and the runner check, `tests/CheckRunner.cmake`, which replays records with
`runner.exe` and checks what it prints and the code it exits with:

```powershell
ctest --preset windows-debug
```

One of the book's Chapter 7 tests, "The View hides the draw pile's order",
is marked `expected_failures(1)`: it expects the View's draw pile sorted by
card id, and ours sorts it by number. CTest passes while it fails once, and
reports it if it ever fails more or less than once.

Of the book's Chapter 11 tests, "An enemy's statuses go to the hero, and its
triggers' to itself" is marked `skip()`, as not comparable: it checks where
an effect goes when the data leaves its target out, and our format always
names it.

Of the book's Chapter 12 tests, `Chapter12UndoTests.cpp` isn't copied: it
tests taking a card back, which our game doesn't have yet. Two of the
others found rules that ours then took from the first build, as
`docs/DECISIONS.md` records, and both pass: "Half an odd health rounds
down, as every half does" found that below half health goes by half the
most health, rounded down, and "A chance needs two picks, each a move with
a weight of 1 to 99" found that a chance needs at least two picks, weighted
1 to 99. Three are marked `expected_failures(1)`, since each checks a rule
of the book's where ours kept its own:

- "Below half means below it, and the pattern waits for a rule" expects the
  pattern to wait while a rule's move is made, and in ours that move takes
  its turn in the pattern, which then goes on.
- "The last enemy's death ends the fight before anything answers" expects
  nothing to answer the last enemy's death, and ours wakes what answers it,
  as it does for every death.
- "Only an enemy can call enemies in, and only ones the data has" expects a
  card that calls an enemy in to be refused, and ours lets a card call
  enemies in.

CTest passes while each of the three fails once, and reports any of them
that fails more or less than once.

For a Release build, use `windows-release` in the same commands. Its
programs are in `out\build\windows-release\`.

The game, the runner and the tests all load the data files from `data/` in
this folder, whose path CMake builds into them as `DATA_DIR`, so a change to
a data file shows the next time any of them starts, with no build. So the
game needs this folder where it was built, and shipping it, in Chapter 29,
means giving it a copy of its own. The game starts with a choice of fight:
against the Pale Crawler, two Drip Bats, the Tunnel Worm or the Swarm
Mother, with the starting deck or one of every card in `data/cards.json`,
and with one find from `data/finds.json`, or none. Each choice stays as it
was left for the next fight, and Start begins it. If the data files have
problems, the game lists them all in place of a fight, and the runner
prints them and stops. The files' format, and the words of every problem,
are in `docs/DATA.md`.

The fight's screen draws up to three enemies in boxes of the usual size,
the dead too. A View with more, as the Swarm Mother's calls make, has only
the living in the row, sharing it in narrower boxes with tiny text. An
enemy that won't act shows "Next: won't act", whatever the Light, and one
that has arrived since your last turn ended has an "Arrived" tab. An
attack whose hit lands more than once says so under its number, as in
"hits twice".

There's no picture mode yet. To look at the screen without a window, a
throwaway harness in `out/` can build the files in `src/game` with SDL's
software renderer, `SDL_CreateSoftwareRenderer()` on a surface, and save
PNGs with `SDL_SavePNG()`, as `out/ch12/shots.cpp` does.

To start the game unseen and silent, with no window and no sound, set these
in the same PowerShell first. SDL then draws with its software renderer:

```powershell
$env:SDL_VIDEO_DRIVER = "offscreen"
$env:SDL_AUDIO_DRIVER = "dummy"
```

## Records and Hashes

When a fight ends, the game saves it in a `saves` folder next to
`Wickdown.exe`, in a file named after the fight's foe and its seed, such as
`out\build\windows-debug\saves\crawler-7.txt`, `bats-7.txt`, `worm-7.txt`
or `mother-7.txt`. A save is a
`rules::SavedFight`: three lines that say how the fight began, and then its
record, just as `Record::toText()` writes it, which the shared `Record.h`
keeps as it was:

```
foe bats
deck every_card
finds glowstone
version 2
seed 7
play 0 1
```

The foe is `crawler`, the Pale Crawler; `bats`, two Drip Bats; `worm`, the
Tunnel Worm; or `mother`, the Swarm Mother. The deck is `starting` or
`every_card`, and `finds` is followed by each find's id, or by nothing for
none. The game and the runner both make the fight from
`rules::starterFight()`, with the deck from the save and the starting deck
and health from `data/tuning.json`, so the runner can replay any fight the
game saves. A record on its own, such as the golden record, is a save that
doesn't say how its fight began, so the runner gives it the starting deck
and no find. The foe is the one named after the record, if one is, or else
the one the save says, or else the one the file's name starts with, as the
game names them. Told nothing, with a name that starts with no foe's, such
as `first_fight.txt`, it takes the Pale Crawler. It prints the fight's final
hash, as 16 hexadecimal digits. The game saves a fight only once it's over,
so if a save's choices run out while its fight is still going, the runner
says so, prints no hash, and exits with 1:

```powershell
.\out\build\windows-debug\runner.exe replay tests\records\first_fight.txt
$saves = ".\out\build\windows-debug\saves"
.\out\build\windows-debug\runner.exe replay $saves\bats-7.txt
```

With no command, the runner ends three turns of the fight against the Pale
Crawler from seed 7, with the starting deck and no find, and prints every
event, and `runner.exe bats`, `runner.exe worm` and `runner.exe mother` do
the same against the other foes.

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
