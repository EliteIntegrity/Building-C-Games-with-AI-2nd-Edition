# src/platform

## What It Does

The platform, in the namespace `platform`: SDL's main callbacks, which
start the program and hand its App each event and each frame; the window,
which draws at 1280 by 720 game units and scales that to fit, with bars at
the edges, and turns the pointer's place into game units; and the saves
folder, in the program's own folder, where the game keeps its saves and
its volumes, and the only code that reads and writes them, each save
written whole beside its file before it takes the file's place, as the
views and saves check holds the rest to. It's the only part that changes
for the browser, and from Chapter 23, `Browser.h`, a shared header, is the
only place in the game that knows it runs in one: what the browser changes
is in `docs/PLATFORM.md`, and only the platform and the game may include
it. The platform's window clears each frame, and is the only thing outside
the drawing layer that draws with SDL, as the drawing check allows.

From Chapter 23, `Browser.cpp` answers false, as every build for Windows
does, and Chapter 24's build gives the browser's answer there. The main
callbacks tell the app the window's size in pixels as it opens and each
time it changes, with `App::resize()`, and in a browser never end the
program, whatever the app asks. A mouse and a finger are one pointer, in
`Pointer.h`: SDL makes the first finger down the mouse and ignores the rest,
and `pointerLeaves()` says when the pointer has gone, which the game tells
the screen that shows. `switchFullScreen()`, in `Window.h`, switches the
window as F11 and the title's Full Screen button ask. In a browser the
saves keep only `run.txt` and `settings.txt`, as `keeps()` says: any other
name is saved, read and renamed by nothing, saying so. Where a browser
keeps those two, the page's local storage, is Chapter 24's.

## What It May Use

SDL, and nothing of the game's other parts.

## Where to Start Reading

`App.h`, the program the platform runs, then `MainCallbacks.cpp`, which
runs it, then `Window.h` and `Saves.h`, and `Browser.h`, where it runs,
and `Pointer.h`, the pointer.

## Its Files

- `App.h`: an App, the program that runs in the window.
- `Browser.cpp`: Windows' answer to whether the game runs in a browser.
- `Browser.h`: whether the game runs in a browser. A shared header.
- `CMakeLists.txt`: the platform's library.
- `MainCallbacks.cpp`: SDL's main callbacks.
- `Pointer.cpp`: when the pointer leaves.
- `Pointer.h`: a mouse and a finger as one pointer.
- `Saves.cpp`: saving, reading and renaming text in the saves folder.
- `Saves.h`: the saves folder, and saving, reading and setting aside a
  file in it.
- `Window.cpp`: the window, opened and letterboxed.
- `Window.h`: the game's window and its renderer.
