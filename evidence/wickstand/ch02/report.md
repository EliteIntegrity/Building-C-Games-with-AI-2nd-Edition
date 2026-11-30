# Wickstand's First Session, Chapter 2

19 November 2026. A fresh Claude instance (Claude Opus 5.5, as a Claude Code subagent), given only Wickstand's folder as its first commit left it (`2e29d47`), its standing orders, and the brief in `brief.md`, word for word. The message that carried the brief also told it to work only in its folder, to follow its standing orders, and to start the program, if at all, unseen and silent, and make sure it closed, which is why it says "as you asked". The harness's counters at its hand-back stood at 25 tool uses, 137,913 tokens and 668,528 ms, about 11 minutes. Its work was committed as `fb8dd6d`, "Open a dark 1280 by 720 window with SDL3". What it said, word for word:

---

The program is built and starts. Run unseen and silent as you asked, it was still running after four seconds, and it closed when I stopped it with nothing left behind. I couldn't press Escape or click the close button in that mode, so those two are yours to try. Nothing is committed.

**How to run it yourself**
- **Quickest:** double-click `C:\LCPPBBG\WITH AI\wickstand\build\Wickstand.exe`. It's already built, with SDL3.dll next to it. You should see a 1280 by 720 window titled "Wickstand" with a dark blue-grey background, which closes with Escape or the close button.
- **In Visual Studio 2026:** File > Open > Folder, pick `C:\LCPPBBG\WITH AI\wickstand` and let CMake finish. Then choose `Wickstand.exe` in the startup item drop-down and press F5. It builds its own copy under `out\build`, which git ignores. I didn't open the Visual Studio window itself, but I built with the same Ninja and x64 compiler it uses.
- **From PowerShell:** the five lines in the new "Building and Running" section of `AGENTS.md`. They print a "'vswhere.exe' is not recognized" line, which does no harm.

**What I changed**
- `CMakeLists.txt` (new, 20 lines):
  - It uses only the SDL3 package in `third_party`, never one installed elsewhere.
  - It builds a windowed C++20 program, so no console window opens with it.
  - It copies SDL3.dll next to the program after each build.
- `src/main.cpp` (new, 50 lines): the window, the dark background, and closing on Escape or the close button. Two choices you might not expect:
  - It uses SDL3's "main callbacks", where SDL runs the loop and calls four functions, instead of a `while` loop. `AGENTS.md` says the browser comes later, and this structure carries over to it unchanged. I can switch to a plain loop if you'd rather.
  - It waits for each screen refresh before drawing the next frame (one line). Without that, an empty window would keep a CPU core busy. In the test run it used under half a second of CPU in four seconds.
- `AGENTS.md`: two short sections added, as its rules ask, with nothing existing changed:
  - **Building and Running:** how to build in Visual Studio and from PowerShell, where the tools are, that SDL3 is 64-bit only, and how to check it starts unseen.
  - **The Code:** why the program uses the callbacks.

**How I checked it**
- The build gave no warnings, and a throwaway build at the strictest warning level also passed. I deleted it afterwards.
- I deleted `build` and rebuilt it from scratch with the exact commands in `AGENTS.md`, which worked. Then I ran the start check again on that build, and it passed again.
- Every line is 80 characters or fewer, and the files use LF line endings to match `.gitattributes`.

`git status` shows `AGENTS.md` changed, and `CMakeLists.txt` and `src/main.cpp` new. I left the `build` folder in place so you can run the program; git ignores it.
