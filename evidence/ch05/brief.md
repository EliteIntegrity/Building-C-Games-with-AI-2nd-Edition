Build the real game's skeleton on `main`, following `docs/ARCHITECTURE.md`.
It won't do much yet, but every part of the build should be in place. The
game is called Wickdown, so name the program and its window that.

- The rules are a library in `src/rules`, with no SDL in it. Its headers are
  the contract, so don't change their public parts. Write the code behind
  them so that the contract's tests, in `tests/contracts`, pass.
- `platform` has SDL3's main callbacks rather than a loop, so a browser can
  run the game later, and the window, letterboxed at 1280 by 720.
- The game program, in `src/game`, shows a fight against a Pale Crawler in
  SDL's own debug text: the turn, the hero's health and the enemy's, the
  last few events, and an End Turn button that makes its choice through
  `Fight::apply()`.
- The tests use doctest, from `third_party/doctest`.
- The runner, in `src/runner`, is a program with no window that starts the
  same fight, ends three turns, and prints every event.
- Add `CMakePresets.json` with `windows-debug` and `windows-release`, so
  Visual Studio and the terminal build the same way, and treat warnings as
  errors (`/W4 /WX`). Add the include check that `docs/ARCHITECTURE.md`
  describes.

Build both presets, run the tests, and tell me how to run each program.
