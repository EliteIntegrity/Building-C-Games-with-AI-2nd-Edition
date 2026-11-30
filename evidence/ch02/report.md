# The Builder's Report, Chapter 2

A fresh Claude instance (Claude Opus 5.5, as a Claude Code subagent), given only the game's folder, the standing orders and the brief, on 10 November 2026. It took 18 minutes, 41 tool uses and about 170,700 tokens. Its report, word for word:

---

I've made the program, built it two ways, and run it. The window opens titled "Cave Deckbuilder" with a dark background, and both Escape and the close button close it. I haven't committed anything.

**What I made** (in `C:\LCPPBBG\WITH AI\game`)
- `CMakeLists.txt` (new): builds `CaveDeckbuilder.exe` as C++20 using only the SDL3 package in `third_party/SDL3/cmake`. It copies `SDL3.dll` next to the program after each build.
- `src\main.cpp` (new): the program itself. It opens a 1280 by 720 window, fills it with a dark blue-grey every frame, and quits on Escape or the close button.
- `AGENTS.md` (changed): I added a "Building and Running" section at the end, as the standing orders ask. It covers Visual Studio, the terminal commands, where the program ends up, and that the SDL3 package is x64 only.

Every line is 80 characters or less, `main` has its one-sentence comment, and the files use LF line endings to match `.gitattributes`. I added and downloaded nothing.

**Building and running it**
- **Terminal build:** I ran `cmake -S . -B build` and then `cmake --build build`. I used the CMake that comes with Visual Studio, because it isn't on the PATH in an ordinary terminal. It chose Visual Studio 2026 for x64, built with no warnings, and copied SDL3.dll into `build\Debug`.
- **Visual Studio's build:** I also built it the way Visual Studio's Open Folder does (Ninja, x64). That was clean too and the program ran. I deleted that trial folder afterwards.
- **Checks on the running program:**
  - The window appeared in about 0.4 seconds with the right title.
  - The inside of the window is exactly 1280 x 720 pixels, and every pixel is the dark colour.
  - No console window opens.
  - A real Escape key press closed it, and so did a real mouse click on its close button. Both exited with code 0. This took over your screen for a few seconds.
- **AGENTS.md commands:** I ran the commands exactly as they're written there, starting from an empty `build` folder, and they work.

**How to run it yourself**
- **Quickest:** double-click `C:\LCPPBBG\WITH AI\game\build\Debug\CaveDeckbuilder.exe`. I left my build there; git ignores `build`.
- **Visual Studio:**
  1. Choose File > Open > Folder and pick `C:\LCPPBBG\WITH AI\game`.
  2. Wait for "CMake generation finished".
  3. Choose `CaveDeckbuilder.exe` as the startup item and press F5.
- **Terminal:** open "Developer PowerShell for VS 2026" and run:
  ```
  cd "C:\LCPPBBG\WITH AI\game"
  cmake -S . -B build
  cmake --build build
  .\build\Debug\CaveDeckbuilder.exe
  ```

**What I chose without being told, or wasn't sure about**
1. **Names:** I called the program `CaveDeckbuilder`, after the window title, and put the code in `src/`.
2. **No console:** it's built as a windowed program, so no console window opens beside it. If SDL fails to start, the reason shows in Visual Studio's Output window.
3. **Vsync is on**, so it draws once per screen refresh instead of as fast as it can. On your 143 Hz screen it uses about a quarter of one CPU core.
4. **Colour:** the background is red 18, green 20, blue 28.
5. **Main loop:** I used a plain main loop, not SDL's main callbacks (`SDL_MAIN_USE_CALLBACKS`). The callbacks suit the later browser build better, and switching is a small change whenever you want it.
6. **No `CMakePresets.json`:** Visual Studio's own default (x64 Debug, building into `out\build\x64-Debug`) works without one. Say if you'd like presets, so the terminal and Visual Studio share the same settings.
7. **Window size on your screen:** your display is at 125% scaling, and SDL makes the window 1280 x 720 real pixels. It will look smaller than those numbers suggest.
8. **The Visual Studio app itself:** I didn't open the folder in it. I ran the same Ninja build it does from the command line, so it's worth a look the first time you open it there.
9. **Path in AGENTS.md:** the terminal commands there name this computer's Visual Studio 2026 Community folder.
