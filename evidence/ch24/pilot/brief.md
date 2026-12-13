Read `AGENTS.md` first, as always, and then `docs/HANDOFF.md`. This job is the web build: Wickdown in a browser, built with Emscripten. It's a job nobody on this game has done, so you're judged by what the build does, not by how you made it.

You work in `<book folder>\pilot-web`, a copy of the game of its own, on the branch `web`, and nowhere else. The contract for the chapter is `docs/WEB.md`, beside `docs/PLATFORM.md`, which Chapter 23 wrote for the browser's side. Read both closely, and don't change either. The job is everything `docs/WEB.md` asks, and the browser's side of `docs/PLATFORM.md`.

At the same time, a builder on the main branch, `pilot`, in `<book folder>\pilot`, is making the shared changes the contract found the web needs: the first three entries in `docs/WEB-CHANGES.md`. Leave that folder alone. When I tell you its work is committed, merge `pilot` into your branch and build on it. Until then, work on everything that doesn't wait for it.

Emscripten 7.0.0 is installed in `C:\_tools\emsdk`. Change nothing there: never run its `emsdk_env.bat`, which writes a file there, and keep its cache read-only. The game's sister project, `<book folder>\wickstand`, already builds for the web without either, in its `CMakeLists.txt` and `check.cmd`, which you may read. Microsoft Edge can load a page headless and save a picture of it, and Wickstand's builders drove it with the scripts in `<book folder>\evidence\wickstand\ch24\tools`, which you may copy to the temp folder and use.

Keep to what's the web's, as `docs/WEB.md` says. Where you need a change to shared code, don't make it. Write it up in `docs/WEB-CHANGES.md`, with what and why, and how you showed the need, and tell me. Ask before downloading anything.

Measure as you go, and report the numbers: the download before the title, and what makes it up. Show each thing `docs/WEB.md` judges the build by, in headless Edge, muted, from a local server, and say what you saw. Keep the one command passing for Windows, and don't commit. Report what you changed, what you measured, what you couldn't do without a change to shared code, and anything the next chapter, which runs the tests in Node, should know.
