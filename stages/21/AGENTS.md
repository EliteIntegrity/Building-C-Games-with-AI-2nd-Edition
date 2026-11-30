# Standing Orders

These are the rules for anyone working on this game, human or AI. Read them
before every job.

## The Project

A deckbuilder in C++20 with SDL3, for Windows first and the browser later.
Visual Studio 2026 is installed, with its CMake and Ninja. SDL3's Visual C++
package is in `third_party/SDL3`, and nlohmann/json 3.12.0, one header, is
in `third_party/nlohmann`. From Chapter 15, SDL3_ttf 3.2.2's Visual C++
package is in `third_party/SDL3_ttf`, and the game's font, Roboto Mono, in
its Light and SemiBold weights, is in `third_party/RobotoMono`, each with
its licenses. The real canvas draws its text with them, as "How the Code Is
Laid Out" says. From Chapter 20, SDL3_mixer 3.2.4's source, with its
license, is in `third_party/SDL3_mixer`, and the game's sounds and music are
in `assets/sounds` and `assets/music`, as the Sound Engineer and the
Composer delivered them, each file named as `src/sound/Cues.h` and
`src/sound/Mood.h` name it. From Chapter 21, the game's pictures are in
`assets/pictures`, as Codex painted them to the art orders in the book's
evidence, each named as `src/screen/Pictures.h` names it.

## Rules

- Build with CMake, so Visual Studio can open the folder.
- Don't add or download a library without asking me first.
- Keep code lines to 80 characters, and give every type and function a
  one-sentence comment that says what it's for.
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
- Shared headers change only with my OK. They're listed in
  `docs/ARCHITECTURE.md`, under "Where the Parts Meet".
- No one edits a contract to make it pass. If a contract looks wrong, stop
  and tell me. The contract is more than its tests in `tests/contracts`:
  the shared headers and `docs/DATA.md` are part of it too. The contract
  check holds each of those files to its hash in `tests/contracts.sha256`,
  and that list changes only with my OK, along with the change it records.
- When you learn something the next session will need, such as how to build
  the game, add it to this file.

## Who Owns What, in Part 3

From Chapter 16 until Chapter 19 merges the work, three builders work at
once: the run builder, the table builder and the content builder. Each has
a working copy of its own, a git worktree on a branch of its own, and
changes only what this table says it owns. If a job needs a change to
anything else, stop and tell me what, and why, before you make it.

| What | Who owns it |
|---|---|
| `src/rules`, `src/content`, `src/game`, `src/runner` and `src/screen/run` | The run builder |
| The tests in `tests/engine` and `tests/screen/run`, and `tests/CMakeLists.txt` | The run builder |
| `src/screen/table` and `src/screen/debug`, and the tests in `tests/screen/table`, `tests/screen/FightScreenTests.cpp` among them | The table builder |
| `data/encounters.json`, `data/discoveries.json`, `data/tuning.json`, and the three starting cards' mended forms in `data/cards.json` | The run builder |
| The rest of `data/` | The content builder |
| Everything else: the files in `src/screen` itself, `src/screen/draw`, `src/platform`, the rest of `tests/screen`, `tests/canvas`, `tests/contracts`, `tests/book`, `tests/records`, the checks in `tests/*.cmake`, the top `CMakeLists.txt`, `CMakePresets.json`, `check.ps1`, `third_party`, this file and `docs/` | Me. They're frozen while the three of you work |

- The run's screens show a fight on the card table, with the dev screen
  over it, so the table builder keeps the public parts of `FightScreen.h`
  and `DevScreen.h` as they are, and changes everything behind them
  freely.
- Put anything you'd add to this file or to `docs/` in your report
  instead, and I'll add it when the work is merged.
- Contracts and shared headers still change only with my OK, as above.

## Code Style

- Braces go on their own lines.
- Types are PascalCase. Functions and variables are camelCase.
- Private members end with an underscore, as in `light_`.
- Keep every file to 500 lines or fewer. When one grows past that, split it.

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
- `sound`: `platform`, SDL and, from Chapter 20, SDL3_mixer.
- `screen/draw`: `platform`, SDL and SDL_ttf, and nothing from `rules`.
- `screen`: from `rules`, the fronts of a fight and a run, Choice, Event,
  View and the catalog; `screen/draw`; `sound`; `platform`; and SDL.
- `game`: every part.
- `tests`: `rules`, `content`, `bot`, the screens in `screen`, the canvas in
  `screen/draw`, `Canvas.h`, from Chapter 20 the sound's shared headers,
  `Cues.h`, `Mood.h`, `Sound.h` and `MixerSound.h`, and doctest. Tests may
  read the whole state.
- `tests/canvas`, the real canvas's harness, from Chapter 15: `screen/draw`,
  SDL, the tests' own files, for the contract's checks of a canvas's text,
  from Chapter 21 the list of pictures, `screen/Pictures.h`, and doctest.
- `runner`: `rules`, `content` and `bot`.

The catalog is every card, enemy, find and discovery, as `content` loaded
them. The screen and the bot may read it: the View carries ids, and anything
printed on a card or known about an enemy comes from the catalog. What's off
limits is the fight beyond its View.

The include check, `tests/CheckIncludes.cmake`, checks every `#include` in
`src/` and `tests/` against this list, and CTest runs it with the tests.
The shared headers in `rules` are listed by kind in
`tests/SharedHeaders.cmake`, which the include check and the contract check
both read, so a new shared header goes in its list there too. The drawing
layer's shared header, `Canvas.h`, is listed there as well, and the tests
may include it, as `screen/draw:Canvas`, but nothing else of
`screen/draw`, since the rest may use SDL. A screen's header names SDL's
event as `union SDL_Event;` rather than including SDL, so the tests can
include it and still see nothing of SDL.

From Chapter 15, every screen draws through one drawing layer, the
`screen::draw::Canvas` in `src/screen/draw/Canvas.h`, and never with SDL
itself. It's a shared header and part of the contract: it fills and
outlines boxes, draws lines, a line of text in a box, sized and aligned,
and a line of spans, each a piece of text with its own color and weight;
it measures a line's width and height, and wraps text and spans to a
width, by rules it states; it draws a picture by name into a box, a
missing one as a box labeled with its name; and it lights the whole screen
by the lamp's Light. Everything is in whole game units, 1280 by 720
whatever the window's size.

The real canvas is `SdlCanvas`, in `src/screen/draw/SdlCanvas.h`, behind
the header. It draws with SDL's renderer, which the platform's window
scales to fit; its text with SDL_ttf, in Roboto Mono, which `Fonts.h`
opens at the five sizes in both weights; and its pictures from the PNG
files in its pictures' folder, a picture named `enemies/pale_crawler` being
`enemies/pale_crawler.png` there, and a missing one a labeled box. It
measures with Fonts, whose widths are exactly the recording canvas's, every
character 3/5 of its size, and whose lines are within a unit of them, and
wraps by Canvas.h's rules with those widths, in `TextWrap.cpp`, which is
its own, not the recording canvas's. `Lamplight.h` works out the lamplight:
black laid over the screen, see-through where it's lit, dimming all of it
and closing in from the edges as the Light falls. A canvas can measure
before it has a renderer, so a screen can wrap its text before the first
frame. The game's apps are `CanvasApp`s, in `CanvasApp.h`, which hand
each frame the real canvas, so nothing outside the drawing layer draws
with SDL: the drawing check, below, holds every screen, the game program
and the sound to that.

The screen part, `src/screen`, keeps apart what different builders work
on, each folder with a namespace of its own, so they never touch the same
files or clash over a name:

- `src/screen/draw`, `screen::draw`: the drawing layer, a library of its
  own, `screen_draw`.
- `src/screen/debug`, `screen::debug`: the game's debug screens: the choice
  of fight, the fight, its log, the dev screen and the list of the data's
  problems, until the run's screens and the card table take their places.
- `src/screen/run`, `screen::run`: the run's screens, from Chapter 16.
- `src/screen/table`, `screen::table`: the card table, from Chapter 17.

What every screen shares is at the top, in the namespace `screen`: the
words for a fight, which name its enemies, its events and the parts of its
numbers. Each folder lists its own files, with
`target_sources(screen PRIVATE ...)`, in its own `CMakeLists.txt`, and so
do the tests' folders for the screens, `tests/screen/run` and
`tests/screen/table`, so a builder adds files without touching anyone
else's list. The screens may include only the rules' shared headers, so
the game hands them what only the rules' own headers say: the choice's
options, which `src/game/FightOffer.cpp` makes from
`rules/StarterFight.h`, the line saying how a fight began, and
`rules::eventLine()`, for the dev screen. The game program wires the parts
together: `game::DebugFight` keeps the fight, makes the choices the screens
ask for, starts fights and saves them. Naming an enemy, as in "left Drip
Bat", is the screens' job, so `enemyName()` is theirs, in
`src/screen/EnemyName.h`, and its tests are in
`tests/screen/EnemyNameTests.cpp`.

A screen's test hands the screen the recording canvas, `RecordingCanvas`
in `tests/contracts/RecordingCanvas.h`, which draws nothing and records
each call as it was made, with its place in the order, so the test can
check what was drawn where without a window. Its helpers find the calls of
a kind, with a text or of a picture, over a point or inside an area, and
the text drawn inside one. It measures by its own rules, which stand in
for Roboto Mono's: every character is 3/5 of its font's size wide, in
either weight, and a line 4/3 of it tall, rounded down, so a Small
character is 12 units wide and a Small line 26 tall. It has only the
pictures it's given, so in most tests every picture is missing. The
checks `checkMeasuring()`, `checkWrapping()` and `checkSpanWrapping()`, in
`tests/contracts/TextCheck.h`, hold any canvas's measuring and wrapping to
the rules in `Canvas.h` that hold whatever its font, measuring only with
that canvas's own widths, so they check the real canvas too, in its own
harness, `canvas_tests.exe`, whose files are in `tests/canvas`. It opens
Roboto Mono with no window, and draws on a surface with SDL's software
renderer, so it reads back what each call drew, the lamplight at every
Light among them. `tests/screen/FightScreenTests.cpp` draws the fight's
debug screen on the recording canvas, and checks what it drew and where,
and what a click on it asks, through `FightScreen::press()` and
`release()`, which take points rather than SDL's events.

A fight's rules are spread over a few of the rules' own files, so each rule
is in one place. `FightSteps.cpp` has the turns and the steps they're made
of, the dev screen's commands among them, `FightEffects.cpp` what each
effect does, calling enemies in among them, `Moments.cpp` whose triggers
act at each moment, and in what order, and `Plans.cpp` how each enemy plans
its move as the hero's turn starts: its rules, its pattern and its chances.
Each moment comes from one place in the steps, which `Moments.cpp` lists.
`TakeBack.cpp` has taking a card back: `apply()` keeps the fight as it
was before each choice made since the turn started, but for ending the
turn, which lets them all go, and `takeBack()` puts the last one back. It
never touches the random streams, since a choice that drew a number
can't be taken back.
`StatusRules.cpp` has what each status does to a hit or a Guard, as the part
it adds, and how it changes as a turn ends, and `PerkRules.cpp` what each
perk changes, the Dark's extra damage included, as parts too. `Amounts.cpp`
puts them together into the parts a hit or a Guard is made of, as
`Part.h` says, which add up to what it comes to, for the steps and for the
numbers the intentions show, so each number is worked out once, with its
parts. `Describe.cpp` writes a fight as text, for `describe()` and the
hash, and writes Chapter 11's things only when a fight has them, an enemy's
plan and its rules used only while it has them, and never Chapter 14's
parts, by and id, so the golden records keep their hashes. It also writes
each event as a line, with its parts, for the runner and the dev screen.

An enemy called into a fight is added to the end of `FightState::enemies`,
which can move every enemy in memory. So the steps find an enemy by its
place each time, and never keep a reference to one across anything that
could call one in.

From Chapter 20, every screen plays its sounds through one Sound, the
`sound::Sound` in `src/sound/Sound.h`, as it draws through the Canvas: it
plays a cue once, and sets the mood that plays beneath everything. The
cues are in `Cues.h`, each named as its file is, with what plays it, and
the mood, which follows the Light the player sees, in `Mood.h`. The game
hands a screen the real sound, `MixerSound`, in `MixerSound.h`, which plays
through SDL3_mixer, and a screen's test hands it the recording sound,
`RecordingSound` in `tests/contracts/RecordingSound.h`, which keeps each
request in order. The real sound can mix into memory, with no audio
device, so the tests play it there, and check what it played. All four
headers are shared headers, listed in `tests/SharedHeaders.cmake`, and
hold nothing from SDL. A missing sound stays silent, as a missing picture
is a labeled box.

From Chapter 21, the game's pictures are listed in `src/screen/Pictures.h`,
a shared header: each by its name, which is its file's path in
`assets/pictures` without `.png`, as the Canvas names it, with its size in
pixels and whether it has a background, as the art orders give them. The
caver, `caver`, and the enemies, `enemies/<id>`, are figures cut out of
their backgrounds, standing on their pictures' bottom edges; the cards'
pictures, `cards/<id>`, the caves, `caves/upper`, `middle`, `deep` and
`boss`, and the title's, `title`, are painted to their edges. A mended card
shows its card's picture, as `cardPicture()` says, an enemy its own, as
`enemyPicture()` does, and a fight the cave `cavePicture()` names. Every
Canvas draws a picture at its own shape, fitted inside the box it's given
and never stretched, in the middle across and on the box's bottom edge, as
`fittedBox()` in `Canvas.h` says, so a screen that wants a picture to fill
a box gives it a box of the picture's shape, from its size in the list. A
test hands the recording canvas pictures with their sizes, with
`addPicture()`, or every picture in the list, with `giveEveryPicture()` in
`tests/contracts/PictureFiles.h`, and each Picture call records the box it
was drawn in as `drawn`.

The card table paints the fight's cave over the whole screen, as
`CardTable::setCave()` is told, the upper caves' until then: the game tells
it the run's zone's, or the boss's, every frame, and the practice fights
keep the upper caves'. The cave's floor is `FLOOR`, 452 units down, as the
art orders painted it, and the caver stands on it in `CAVER_BOX`, beside
its panel, and each enemy under its panel, in a square box from
`figureBox()`, bigger the more health it has. The cave, the caver and the
enemies are drawn before the lamplight, and every number, word and card
after it, so the lamp never darkens them. A card's picture is on top of
the card, at its shape, with its cost, its kind and its name over its
edges; a card too small for one, as the card played at an enemy is, has
none. Each hit whose attacker isn't its target is a blow, which crosses the
table from the attacker's chest to the target's in the `BLOW` before its
beat, in `TableBlows.cpp`, so it changes no beat's time; a Bleed isn't one.

A screen that plays is a `screen::Audible`, in `src/screen/Audible.h`,
which the game hands the real sound with `playThrough()`. Until it's handed
one, it plays through silence, so a test that doesn't listen needn't hand
it one, and one that does hands it a `RecordingSound`. Which cue an event
plays is said once, in `screen::eventCue()`, in `src/screen/EventCue.h`, as
`Cues.h` says it beside each cue, and its tests,
`tests/screen/EventCueTests.cpp`, hold it to those words. The card table
plays each event's cue as that event's beat comes; what it finishes at
once, as a press does, or plays out later than `LATE_CUE` in `Timings.h`,
as under the fight's log, plays nothing. The run's own events play through
`screen::run::RunCues`, in `src/screen/run/RunSound.h`, which passes over a
fight's: the game has it hear the run as each choice is made on the run's
screens, and as each of them is drawn, so what a fight's end brought plays
as the screen that shows it does. Buttons play `UiClick`, a card picked up
and put back `UiPickUp` and `UiPutBack`, and the fight's log, the dev
screen and the expedition log `UiPage` as they open, and as they turn a
page. The game sets the mood every frame, in `src/game/RunGameSound.cpp`:
the title's at full Light; in a run, the place's where the hero is, by
`screen::run::placeOf()`, at the Light the card table shows in a fight,
with its log or the dev screen over it, and at the lamp's level elsewhere;
and in the practice fights, the upper caves' at the table's Light.

The real sound plays each one-shot on a track of its own, from a pool, so
the same cue can play over itself; each place's four layers on four
tracks that start and loop together, and never stop while their place
plays, a layer that joins or leaves only fading, so they stay in step; and
each ambience on its own track, so one can fade out as the next fades in.
The lamp's flicker waits between 2.5 and 6 seconds, from the Sound's own
random numbers, before each flicker, the first among them. The title
changes the two volumes, in steps of 10, and the game keeps them in the
saves folder, as `settings.txt`, and hands them to the real sound with
`MixerSound::setVolumes()`.

## Building and Running

`CMakeLists.txt` builds five programs: the game, `Wickdown.exe`;
`runner.exe`, which plays a fight without a window and prints every event,
or replays a saved fight, to its hash or as far as it goes; `tests.exe`,
the doctest tests; `book_tests.exe`, the book's own Chapter 6, 7, 8,
11, 12 and 14 tests; and from Chapter 15, `canvas_tests.exe`, the real
canvas's harness. The book's tests are in `tests/book`,
copied from the book's repository and changed only where our contract names
things differently or chose another convention. One target,
`runtime_dlls`, copies `SDL3.dll` and `SDL3_ttf.dll` into the build folder,
next to the programs, before the game, the harness and, from Chapter 20,
`tests.exe`, which plays the real sound, are linked; the other programs
need neither. Every warning is an error (`/W4 /WX`).

From Chapter 20, SDL3_mixer is built with the game, from its source in
`third_party/SDL3_mixer`, as a static library that the sound part links,
by `src/sound/CMakeLists.txt`, which sets its options: only its WAV and
Ogg Vorbis decoders, the second through stb_vorbis, which is in its
source, and none of its tests, examples or install. It's other people's
code, so it keeps its own warning level, `/W2`, and not our `/W4 /WX`. So
the top `CMakeLists.txt` builds C as well as C++, and the AddressSanitizer
build leaves `/RTC1` out of both. Configuring says which of its decoders
are on: `- enabled:  vorbis_stb wave`.

`CMakePresets.json` holds the three ways to build, `windows-debug`,
`windows-release` and `windows-asan`, so Visual Studio and the terminal
build the same way: with Ninja and Visual C++, for x64, because the SDL3
package holds x64 libraries only. Each preset builds into
`out/build/<preset>/`, with the programs at the top of that folder.
`windows-asan` is the Debug build with AddressSanitizer, which stops a
program at its first bad use of memory, such as reading an enemy through a
reference kept from before a call moved it, and says where. For each
preset there's a workflow too, which configures it, builds it and runs its
tests, stopping at the first of those that fails, as in
`cmake --workflow --preset windows-asan`.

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

Run the tests in the same PowerShell after building:

```powershell
ctest --preset windows-debug
```

CTest runs `tests.exe`, `book_tests.exe` and `canvas_tests.exe`, and these
checks, each a CMake script in `tests/`. The runner check replays the
records, and the others are the standing orders a machine can check, so
none of them rests on anyone's memory:

- The include check, `CheckIncludes.cmake`, checks every `#include` in
  `src/` and `tests/` against what each part may use, as "How the Code Is
  Laid Out" lists it.
- The runner check, `CheckRunner.cmake`, replays every record in
  `tests/records` with `runner.exe`, as "Records and Hashes" says, and
  checks what it prints and the code it exits with.
- The length check, `CheckLengths.cmake`, fails on a line of code over 80
  characters, or a file of code over 500 lines. The code is every C++
  file, CMake file and PowerShell script in `src/`, `tests/` and this
  folder, but not the data files, the docs or the records.
- The test file check, `CheckTestFiles.cmake`, fails on a C++ file in
  `tests/` that isn't in its program, whose tests would never run:
  `book_tests.exe` for the files in `tests/book`, `canvas_tests.exe` for
  those in `tests/canvas`, and `tests.exe` for the rest. Headers count too,
  since each is listed with its program's files.
- The whole numbers check, `CheckWholeNumbers.cmake`, fails on a `float` or
  a `double` in `src/rules`, or a number written with a point or an
  exponent, such as `0.5` or `1e3`, which is a double without the word.
  Comments and strings don't count, so "double quotes" in a comment is
  fine. It takes them out with `CodeOnly.cmake`, as the drawing check does.
- The drawing check, `CheckDrawing.cmake`, from Chapter 15, fails on any
  screen outside the drawing layer, in `src/screen` but not
  `src/screen/draw`, that calls SDL's drawing or text functions, or uses
  what they draw with, and on the game program or the sound doing so:
  every name of SDL's with `Render`, `Texture`, `Surface` or `GPU` in it,
  such as `SDL_RenderFillRect` and `SDL_Renderer`, its blits, its loading
  and saving of pictures, its debug text, and all of SDL_ttf's `TTF_`
  names. Only the drawing layer draws, and the platform's window, which
  clears each frame.
- The picture check, `CheckPictures.cmake`, from Chapter 21, fails on a
  file in `assets/pictures` that isn't a PNG named as the art orders name
  a picture, after a card, an enemy or a cave the data has, and never a
  mended card; on one that isn't its kind's size; on a cut-out figure, the
  caver or an enemy, whose PNG can't be transparent; and on a card, enemy
  or cave with no picture. It reads only each PNG's header, so the real
  canvas's harness reads every picture's pixels with SDL, in
  `tests/canvas/CanvasPictureFileTests.cpp`: a cut-out one has fully
  transparent corners and a fully opaque pixel on its bottom row, and a
  painted one no pixel that isn't fully opaque.
- The contract check, `CheckContracts.cmake`, fails on any change to the
  contract's files: every file in `tests/contracts`, the shared headers,
  the canvas, the sound's and the list of pictures among them, and `docs/DATA.md`. It fails on one whose text isn't as I last committed
  it, a new one, or one that's gone. It checks them against
  `tests/contracts.sha256`, which lists each with the SHA-256 hash of its
  text, so no change to the contract can pass without a change to that
  list, which stands out in the diff. When a change to the contract has my
  OK, the list is written again in the same change, with
  `cmake -DROOT=. -DWRITE=ON -P tests/CheckContracts.cmake`.

One of the book's Chapter 7 tests, "The View hides the draw pile's order",
is marked `expected_failures(1)`: it expects the View's draw pile sorted by
card id, and ours sorts it by number. CTest passes while it fails once, and
reports it if it ever fails more or less than once.

Of the book's Chapter 11 tests, "An enemy's statuses go to the hero, and its
triggers' to itself" is marked `skip()`, as not comparable: it checks where
an effect goes when the data leaves its target out, and our format always
names it.

Of the book's Chapter 12 tests, two found rules that ours then took from
the first build, as `docs/DECISIONS.md` records, and both pass: "Half an odd health rounds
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

The book's Chapter 12 tests of taking a card back, in
`Chapter12UndoTests.cpp`, were copied once ours could, in Chapter 16, and
all eight pass. Ours says why a choice can't be taken back with
`takeBackRefusal()`, so the copies check its reason where the book's check
what `canTakeBack()` gives, and two reasons have other names: the book's
`DrewACard` is our `DrewCard`, and its `UsedChance` our `UsedRandomNumber`.

The book's Chapter 14 tests, in `Chapter14Tests.cpp`, all pass, "A dev
command can be taken back, since it shows nothing new" among them, which
was copied with the tests of taking a card back.

For a Release build, use `windows-release` in the same commands. Its
programs are in `out\build\windows-release\`. For the AddressSanitizer
build, use `windows-asan`. Its programs are in `out\build\windows-asan\`,
and they start only where Visual Studio's build tools are on the PATH,
since the AddressSanitizer DLL they need is there. When one finds a bad
use of memory, it stops with `ERROR: AddressSanitizer`, the kind, such as
`heap-use-after-free`, and the line, and CTest fails its test.

Before you tell me a job is done, run this in this folder, which builds
every preset and runs every check:

```powershell
.\check.ps1
```

It starts Visual Studio's x64 build tools first, unless this PowerShell has
them already, so it's the one command a new PowerShell needs. Then it runs
the workflow of each preset in turn, `windows-debug`, `windows-release` and
`windows-asan`, each of which configures its preset, builds it and runs
CTest. It stops at the first step that fails, says which preset failed,
and exits with 1, so a failed build can't pass for a good one by testing
the programs an earlier build left. Only when every step of every preset
has passed does it say `check.ps1 passed` and exit with 0. It takes about
two minutes the first time, and about 40 seconds once the build folders
are made, most of it the AddressSanitizer build's tests. In a PowerShell
that won't run scripts, run it as
`powershell -ExecutionPolicy Bypass -File .\check.ps1`.

The game, the runner and the tests all load the data files from `data/` in
this folder, whose path CMake builds into them as `DATA_DIR`, so a change to
a data file shows the next time any of them starts, with no build. The game
finds Roboto Mono in `third_party/RobotoMono`, as `FONT_DIR`, and stops
before it opens its window, saying why in SDL's log, if it can't open it,
and its pictures in `assets/pictures`, as `PICTURES_DIR`, where from
Chapter 21 every picture in `src/screen/Pictures.h` is. A picture that
isn't there is a labeled box. From Chapter 20, it finds its
sounds and music in `assets`, as `ASSETS_DIR`, and plays on without any it
can't open, saying which in SDL's log. So the
game needs this folder where it was built, and shipping it, in Chapter 29,
means giving it a copy of its own. The game starts with a choice of fight:
against the Pale Crawler, two Drip Bats, the Tunnel Worm or the Swarm
Mother, with the starting deck or one of every card in `data/cards.json`,
and with one find from `data/finds.json`, or none. Each choice stays as it
was left for the next fight, and Start begins it. If the data files have
problems, the game lists them all in place of a fight, and the runner
prints them and stops. The files' format, and the words of every problem,
are in `docs/DATA.md`.

Every screen draws its text in Roboto Mono, on the real canvas. The
fight's screen draws over the cave, which the lamp lights by the fight's
Light, so it dims and closes in at the edges as the Light falls, while
everything drawn over it stays clear. It draws up to three enemies in boxes
of the usual size, the dead too. A View with more, as the Swarm Mother's
calls make, has only the living in the row, sharing it in narrower boxes
with Tiny text. An
enemy that won't act shows "Next: won't act", whatever the Light, and one
that has arrived since your last turn ended has an "Arrived" tab. Where
the lamp shows a move in full, its intention names it, and under the
number come the move's name, from the catalog, and the number's parts, in
Tiny text, as a line of spans, as in "Swoop 3 + Might 2", the parts after
the first in brass. A Trick, which has no number, shows
only its name. An attack whose hit lands more than once says so under
them, as in "hits twice".

In a fight, the Fight Log button, or L, opens the fight's log at any time,
during the fight or once it's over. It lists everything that's happened,
with each hit's and Guard's number explained from its parts, as in "The
right Drip Bat's Swoop: 3, plus 2 Might, makes 5. Your Guard stops 4, and
you lose 1." F1 opens the dev screen, for us rather than the player. It
shows the seed, which nothing else does while a fight is on, and every
event, just as the runner prints them. Its buttons give the hero any card
in the catalog, set your health or a living enemy's, and save the record
so far, as the next section says. Its commands are choices, so a fight's
record keeps them. Escape goes back to the fight from the log or the dev
screen, and closes the game from the fight or the choice. The log's words
are in `src/screen/LogText.cpp` and `PartText.cpp`, and the dev screen is
`src/screen/debug/DevScreen.cpp`.

There's no picture mode yet. To look at the screen without a window, a
throwaway harness in `out/` can build the files in `src/screen` and
`src/game` with SDL's software renderer, `SDL_CreateSoftwareRenderer()` on
a surface, hand an `SdlCanvas` that renderer with `attach()`, or call a
`CanvasApp`'s `draw()` with it, and save PNGs with `SDL_SavePNG()`, as
`out/ch15-canvas/shots/shots.cpp` does. From Chapter 21,
`out/ch21/shots` is one that plays a whole run from seed 21 with the rules
alone, finishing fights with the dev screen's commands, and draws the
title, the card table in each zone and at the boss, blows crossing it, the
deep's fight in the Dim and the Dark, and the first reward, into
`out/ch21/shots/pictures`. It links the libraries the windows-debug build
made, so build that first, then `cmake -S . -B build -G Ninja` and
`cmake --build build` in its folder, with the build tools started. It drives the game's own
`DebugFight` with clicks and keys, and draws fights set up to show the
screen's pieces and the lamplight at each Light. The older harnesses, in
`out/ch12` and `out/ch14`, drew in SDL's debug text, and no longer build.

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
or `mother-7.txt`. The dev screen's Save button saves the record so far in
the same folder, in the same way, in a file named after the foe, the seed
and how many choices it holds, such as `crawler-7-dev-12.txt`, so a bug
found there comes with its replay. A save is a
`rules::SavedFight`: three lines that say how the fight began, and then its
record, just as `Record::toText()` writes it, which the shared `Record.h`
keeps as it was. From Chapter 14, the dev screen's commands are lines of
the record too: `give heavy_hammer` gives the hero that card, `health 20`
sets the hero's health to 20, and `health 5 0` sets the enemy at place 0
to 5:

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
as `first_fight.txt`, it takes the Pale Crawler. `runner replay` prints the
fight's final hash, as 16 hexadecimal digits. A fight the game saves as it
ends is over, so if a save's choices run out while its fight is still
going, `runner replay` says so, prints no hash, and exits with 1, as it
does for the dev screen's record so far. `runner events` replays any save
as far as its choices go, prints every event, with where each hit and Guard
came from and its parts, and then the hash, or that the fight is still
going, and exits with 0 unless the fight refuses a choice:

```powershell
.\out\build\windows-debug\runner.exe replay tests\records\first_fight.txt
$saves = ".\out\build\windows-debug\saves"
.\out\build\windows-debug\runner.exe replay $saves\bats-7.txt
.\out\build\windows-debug\runner.exe events $saves\crawler-7-dev-12.txt
```

With no command, the runner ends three turns of the fight against the Pale
Crawler from seed 7, with the starting deck and no find, and prints every
event, and `runner.exe bats`, `runner.exe worm` and `runner.exe mother` do
the same against the other foes.

The golden records are in `tests/records`, each with its hash in the file
of the same name ending `.hash`, and the runner check replays every one of
them to its hash. It fails on a record with no hash, and a hash with no
record. `first_fight.txt` is the first fight, a record on its own, which
the contracts replay too. The others are saves, just as the game saves
them, with the starting deck and no find, one for each of the other foes,
so the replays cover chance and called enemies:

- `bats-1.txt`, won against two Drip Bats, where the first one's death
  gives the other 2 Might.
- `worm-1.txt`, won against the Tunnel Worm, whose chance picks Lash and
  then Crush, and whose rule acts once it's below half health.
- `mother-10.txt`, lost to the Swarm Mother, whose chance picks Sting and
  Shelter, which guards her Drip Bats too. She calls four times: twice two
  Drip Bats come, once none do, since five enemies are alive, and last two
  come after two of the others have died.

When the rules change on purpose, `RULES_VERSION` goes up, and the records
are made again before their hashes: the first fight as its contract says,
and each of the others by playing a fight against its foe in the game
until it covers what the record is there for, and copying the save here.
A new golden record can be any fight the game saves. Save each hash with
the runner, in plain ASCII, because Windows PowerShell's `>` writes UTF-16,
which the tests can't read:

```powershell
.\out\build\windows-debug\runner.exe replay tests\records\first_fight.txt |
    Set-Content -Encoding ascii tests\records\first_fight.hash
```

The book's Chapter 7 test keeps its own golden record in
`tests/book/records`, apart from ours: our first fight from seed 42, which
that test played and saved the first time it ran, with the hash in decimal,
as the book's test writes it. When `RULES_VERSION` goes up, delete both
files there and run `book_tests.exe` once to make them again.
