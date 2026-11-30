# My Review, Chapter 2

10 November 2026.

## The Quick Look

- **Three files:** `CMakeLists.txt` (new, 22 lines), `src/main.cpp` (new, 47 lines), and 21 new lines at the end of `AGENTS.md`.
- **Nothing else:** no library added or downloaded, nothing deleted, nothing committed. That's what the brief and the standing orders asked.

## The Full Read

Both files are short enough to read every line.

- **`main.cpp`** checks that SDL started and that the window opened, turns on vsync, closes on the close button or Escape, and cleans up. It's correct.
- **`CMakeLists.txt`** finds SDL3 only in `third_party` (`NO_DEFAULT_PATH`), so another copy on the computer can never be picked up by mistake. It copies the DLL with a generator expression rather than a fixed path, which works for every build type.

## The Checks

- **A clean build of my own,** with Ninja as Visual Studio's Open Folder uses it: no warnings.
- **The program** was still running two seconds after it started, with the title "Cave Deckbuilder", and SDL3.dll was beside it.
- **The standing orders:** no line over 80 characters, Unix line endings, and the one-sentence comment on `main`.

## Worth Saying in the Chapter

1. **It chose a brace style the standing orders didn't mention.** Its braces open on the same line, and the series puts them on their own lines. A style you don't write down is the AI's choice, so Chapter 4 adds it to the standing orders.
2. **It used a plain loop, and said SDL's callbacks would suit the browser better.** Chapter 5 makes that switch, on purpose.
3. **It added its build commands to `AGENTS.md`,** because the standing orders asked it to. The next session starts knowing them.
4. **It was thorough, at a price:** 18 minutes and about 170,700 tokens for a window. It checked the pixels' colour, pressed a real Escape key, clicked the real close button, and built a second way. It also took over the screen for a few seconds to do that. Readers should know an agent can drive their mouse.
5. **It said what it decided on its own:** the name, no console, vsync, the colour, no presets. That list is the most useful part of the report.

## Verdict

Accepted as it is, with nothing sent back. Committed as "Open a dark 1280 by 720 window with SDL3".
