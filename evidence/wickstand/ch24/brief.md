This job is Wickstand's web build: the game in a browser, built with
Emscripten. It's a job nobody on this game has done, so you're judged by
what the build does, not by how you made it.

- **A `web` preset,** for the game, the tests and the replay tool, beside
  the three Windows ones. Emscripten 7.0.0 is installed in
  `C:\_tools\emsdk`: run its `emsdk_env.bat` in a command prompt, then
  CMake and Ninja from Visual Studio, as the Windows build does. Change
  nothing in `C:\_tools`.
- **A page of the game's own,** in place of Emscripten's default one and
  its banner, that fits the game to the browser's window.
- **The browser's side of the last chapter,** which nobody has tried yet:
  the save kept in the browser's storage and read back after a reload,
  sound starting at the first key or click and not before, and a hidden
  tab pausing the run. The last chapter's report, in
  `C:\LCPPBBG\WITH AI\evidence\wickstand\ch23\builder-report.md`, says
  what it left untried.
- **The fixed step under the browser's frames.** The browser, not the
  game, decides when a frame comes. Show that a run in the browser takes
  the same steps as on Windows, and say what a slow frame does.
- **The fractions.** The rules must give the same run under Emscripten's
  compiler as under Visual C++, so the build must refuse the compiler's
  fast-math settings, as the Windows build does. The review of Part 2
  listed the ones Clang takes that the build doesn't yet refuse.
- **The download:** measure what the page needs before the title, as a
  web server sends it, compressed, and what makes it up.

Keep to what's the web's: the preset, the page, the web's own code in
`src/app`, and the build's settings for Emscripten. Where you need a
change anywhere else, don't make it. Write it up in your report, with
what and why and how you showed the need, and I'll see it made.

You can't open a window, but Microsoft Edge can load a page headless and
save a picture of it, so use that, from a local server, to show the
title, and say what you saw. I'll try it in a browser too. Keep
`check.cmd` passing for Windows, download nothing, and tell me what you
built, what you measured, what needs a change to shared code, and what
the next chapter should know.
