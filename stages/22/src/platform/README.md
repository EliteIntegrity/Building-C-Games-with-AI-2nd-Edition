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
for the browser. The
platform's window clears each frame, and is the only thing outside the
drawing layer that draws with SDL, as the drawing check allows.

## What It May Use

SDL, and nothing of the game's other parts.

## Where to Start Reading

`App.h`, the program the platform runs, then `MainCallbacks.cpp`, which
runs it, then `Window.h` and `Saves.h`.

## Its Files

- `App.h`: an App, the program that runs in the window.
- `CMakeLists.txt`: the platform's library.
- `MainCallbacks.cpp`: SDL's main callbacks.
- `Saves.cpp`: saving, reading and renaming text in the saves folder.
- `Saves.h`: the saves folder, and saving, reading and setting aside a
  file in it.
- `Window.cpp`: the window, opened and letterboxed.
- `Window.h`: the game's window and its renderer.
