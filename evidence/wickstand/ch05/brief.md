Build the real game's skeleton on `main`, following `docs/ARCHITECTURE.md`
and `docs/DECISIONS.md`. It won't do much yet, but every part of the build
should be in place.

- Each part is a library in its own folder under `src`, as the
  architecture's table says, and only `app` and `look` may use SDL.
- `base` is complete: the vectors, angles, easing, noise and seeded random
  numbers, and its own sine, cosine, arctangent and exponential. Its tests
  pin their exact results, saved once from a Windows build, which the
  browser build must match later.
- The rules' front is in place: a run made from a seed, which advances in
  fixed steps of 1/120 second and keeps its record. There's nothing in the
  chamber yet.
- `app` has SDL3's main callbacks and the window, resizable, with the 640
  by 360 view scaled up to it in whole steps. The flow runs the steps that
  are due, and the view shows the run's time in SDL's debug text.
- The tests use doctest, from `third_party/doctest`, and CTest runs them
  with the border check the architecture describes.
- Add `CMakePresets.json` with `windows-debug` and `windows-release`, and
  treat warnings as errors (`/W4 /WX`), with the compiler settings the
  decisions name.

Build both presets, run the tests, and tell me how to run the game.
