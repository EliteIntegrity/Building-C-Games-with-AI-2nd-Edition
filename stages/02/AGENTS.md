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
