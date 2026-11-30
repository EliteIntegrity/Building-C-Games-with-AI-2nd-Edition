Make the smallest SDL3 program that works, so we know the tools are set up:
a 1280 by 720 window titled "Cave Deckbuilder", with a dark background, that
closes with Escape or the window's close button.

- Use CMake, so Visual Studio can open the folder. SDL3's CMake files are in
  `third_party/SDL3/cmake`.
- Copy SDL3.dll next to the program after each build, so it runs from Visual
  Studio.
- Build it and run it to check that it starts, then tell me how to run it
  myself.
