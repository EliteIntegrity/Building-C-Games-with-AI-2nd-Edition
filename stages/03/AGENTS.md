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
- When you learn something the next session will need, such as how to build
  the game, add it to this file.

## Building and Running

`CMakeLists.txt` builds the game, `CaveDeckbuilder.exe`, from `src/`, and
copies `SDL3.dll` next to it after each build. The SDL3 package holds x64
libraries only, so build for x64.

- **Visual Studio:** File > Open > Folder, pick this folder, choose
  `CaveDeckbuilder.exe` as the startup item and press F5. It builds into
  `out/build/x64-Debug/`.
- **Terminal:** CMake isn't on the PATH outside Visual Studio's Developer
  PowerShell (where plain `cmake` works), so use the copy that comes with
  Visual Studio. With no generator named, it builds with Visual Studio 2026
  for x64. Run these in this folder:

```powershell
$vs = "C:\Program Files\Microsoft Visual Studio\18\Community"
$cmake = "$vs\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
& $cmake -S . -B build
& $cmake --build build
.\build\Debug\CaveDeckbuilder.exe
```

New source files must be added to the list in `CMakeLists.txt`. The build
warns at level 4 (`/W4`); keep it free of warnings.

## How the Code Is Laid Out

- `src/battle.*`: the rules of one fight and nothing else, with no drawing.
  The numbers to tune are `Tuning` in `battle.h` (the caver's health,
  Stamina, cards a turn and the lamp) and the tables at the top of
  `battle.cpp` (every card, and every enemy's health, moves and anger). The
  rules also decide what the lamp lets the player see (`Battle::sight`); the
  screen and its help boxes must never show more of an enemy's plan than
  that.
- `src/run.*`: the run of five fights: the starting deck, the four early
  fights (two Crawlers and two pairs of bats, shuffled for each run), The
  Unlit as the boss at the end, the cards a win can offer, and the health
  and deck that carry over. Its tables are at the top of `run.cpp`.
- `src/game.*`: the run on screen: layout, animation, mouse and keys, the
  card choice after a win and the end of a run.
- `src/art.*`: the cave, the caver, the enemies, the cards and the icons,
  all drawn in code. There are no image files.
- `src/canvas.*`: smooth shapes, lines and text, drawn as triangles with
  `SDL_RenderGeometry`. `src/font.*` is a home-made line font for it:
  capitals, digits and some punctuation, each drawn from a short path.
  Lower case is drawn as capitals; a missing character shows as a space.
- `src/sound.*`: sound effects made from sine waves and noise when the game
  starts. There are no sound files.
- `src/shots.*`: the screenshot script described below.
- Everything is drawn in 1280 by 720 game units, which the window scales
  and letterboxes, so positions are always in those units.
- Function comments sit with the declarations in the headers; helpers used
  by one `.cpp` file only are commented where they are defined.
- In Debug builds, `std::vector::push_back` is slow, so the canvas writes its
  vertices through plain pointers. A Debug frame takes 3 to 6 ms to draw;
  check `timing.txt` (below) after changing the drawing. Its count of slow
  frames swings from run to run with whatever else the computer is doing,
  so compare a few runs before blaming a change.

## Checking the Look Without Playing

Started with `--shots <folder>`, the game plays a whole scripted run in a
hidden window and saves eleven PNG pictures of it in that folder: the first
hand with the run's track, a card aimed, the cards offered after a win, the
second fight, The Unlit, its grasp, its plan to put the lamp out, the lamp
going out, a turn in the dark, the run won, and a run lost. The scripted
player guards first, and its seed is one where it beats the boss; if a
change to the rules makes it lose, the pictures after the boss show that
instead. It also writes `timing.txt`, which says how long frames took to
draw and how many were slower than 60 frames a second. It's a windowed
program, so PowerShell must be told to wait for it to finish (about a
minute):

```powershell
$game = ".\build\Debug\CaveDeckbuilder.exe"
Start-Process $game -ArgumentList "--shots", "build\shots" -Wait
```

`build/` is ignored by git, so the pictures are never committed. Give each
version of the script a fresh folder, or empty the old one, so pictures
from an older script don't mix in.
