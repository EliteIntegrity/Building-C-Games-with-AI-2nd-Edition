# A Skeleton Brief

For a walking skeleton. Made from the briefs for Wickdown and Wickstand in
Chapter 5 of *Building C++ Games with AI*, with their details as blanks.

---

Build the real game's skeleton on `main`, following `docs/ARCHITECTURE.md`
and `docs/DECISIONS.md`. It won't do much yet, but every part of the build
should be in place.

- Each part is a library in its own folder under `src`, as the
  architecture's table says, and only [the parts allowed] may use SDL.
- [With a contract:] The rules' headers are the contract, so don't change
  their public parts. Write the code behind them so that the contract's
  tests, in `tests/contracts`, pass. [With none yet:] The rules' front is
  in place: [the least it does, such as a fight that only takes turns].
- [The platform's part] has SDL3's main callbacks rather than a loop, so a
  browser can run the game later, and the window, [its size and scaling].
- The game shows [the least there is to see] in SDL's own debug text, and
  [the one thing the player can do] goes through the rules' front.
- [Any other program, such as a runner with no window, and what it does.]
- The tests use doctest, from `third_party/doctest`, and CTest runs them
  with the include check the architecture describes. [What they pin.]
- Add `CMakePresets.json` with `windows-debug` and `windows-release`, and
  treat warnings as errors (`/W4 /WX`).

Build both presets, run the tests, and tell me how to run each program.

---

- Commit the architecture first, and the contract with doctest if there
  is one. Then give each part one line, with the least it must do now.
- With no contract, the builder writes the tests too, so say what they
  must pin, in chosen answers and in long sweeps.
- Ask for proof that each guard rail fails: a forbidden include, and
  planted faults kept as a test. Both of the book's builders did it
  unasked.
- Check by hand what no test can: callbacks and no loop, a rules library
  that links nothing, and input that goes through the rules' front.
