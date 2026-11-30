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
the screen that shows. From Part 4's review, `TouchRelease` holds a
finger's release back until SDL says whether the finger lifted or the
system called its touch off, as a browser does when it takes a touch for a
gesture, and the main callbacks hand the app the release only if it
lifted, and otherwise call `App::cancelPress()`, so a touch called off
clicks nothing. After each frame, in a browser, they tell the page what it
showed, as `App::shows()` says: the title, lit or in the Dark, or
anything else. `switchFullScreen()`, in `Window.h`, switches the
window as F11 and the title's Full Screen button ask. In a browser the
saves keep only `run.txt` and `settings.txt`, as `keeps()` says: any other
name is saved, read and renamed by nothing, saying so. A browser keeps
those two in the page's local storage, from Chapter 24, as below.

From Chapter 24, `Assets.h`, a shared header, is the one way the drawing
layer and the sound reach the game's pictures, sounds and music, as
`docs/WEB.md` says: whether one is ready, `assetReady()`, asking for one,
`wantAsset()`, and a picture decoded, `loadPicture()`. `Assets.cpp` is
Windows' side, where every asset is ready, even one that isn't there,
which opening it finds missing, asking does nothing, and a picture is read
from its PNG with `SDL_LoadPNG()`, for its caller to free. The browser's
side, where an asset is ready once it has arrived and a picture is its
smaller copy, which the browser decoded, is the web's, in
`BrowserAssets.cpp`. From Chapter 25, in the browser's build, neither side
is in the platform's library: each is a library of objects of its own,
chosen as a program is built, as "The Pictures in Node" in `docs/SAME.md`
says. The page alone is given the browser's, `platform_page_assets`, by
`wickdown_page()` in `Page.cmake`, so its code holds no reader of a
picture's file, as the no-decoder check holds it to; and `tests`,
`book_tests` and `canvas_tests`, which run in Node, with no page, are
given Windows', `platform_file_assets`, by `tests/CMakeLists.txt`.

From Chapter 24, the browser's build, as `docs/WEB.md` says, has a side of
its own, which only it compiles, chosen in `CMakeLists.txt`, and where a
file both builds share differs, by `__EMSCRIPTEN__`, which nothing outside
the platform tests: `inBrowser()` answers true; the main callbacks never
end the program, not even at `SDL_EVENT_QUIT`, and tell the page each
frame they show; the window is drawn at the screen's own pixels; the two
saves are kept in the page's local storage, under wickdown/run.txt and
wickdown/settings.txt, through `BrowserPage.cpp`; and the assets are the
page's, through `BrowserAssets.cpp`. The page itself is `Page.html`, the
game's own, which fills the window, shows how far the download has got
until the first frame, fetches what the title needs at once, and what
comes later as the game asks for it, from the title's first frame on, and
starts the page's audio at the first click or key on the title in the
Dark, which from Chapter 25 isn't Escape, since a browser doesn't count it
as a person's. From Part 4's review, its script is `Page.js`, which
`MakePage.cmake` puts into index.html, and the page's folder carries the
font's licenses, in later/licenses, which it never fetches. `Page.cmake`
makes the game the page, and `MakePage.cmake` makes the page's folder,
out/build/web/Wickdown, at every build. The browser's side may include Emscripten's own headers, and
nothing else in the game may.

## What It May Use

SDL, and nothing of the game's other parts. From Chapter 24, in its
browser side only, Emscripten's own headers, such as `emscripten.h`.

## Where to Start Reading

`App.h`, the program the platform runs, then `MainCallbacks.cpp`, which
runs it, then `Window.h` and `Saves.h`, and `Browser.h`, where it runs,
and `Pointer.h`, the pointer. For the browser, `Page.cmake`, then
`Page.html`, the page, and `Page.js`, its script, and `BrowserPage.h` and `BrowserAssets.cpp`, which
reach it.

## Its Files

- `App.h`: an App, the program that runs in the window.
- `Assets.cpp`: the assets on Windows: every one ready, and a picture read
  from its PNG.
- `Assets.h`: the game's assets, whether each is ready, asking for one, and
  a picture decoded. A shared header.
- `Browser.cpp`: whether the game runs in a browser: never on Windows, and
  always in the browser's build.
- `Browser.h`: whether the game runs in a browser. A shared header.
- `BrowserAssets.cpp`: the assets in the browser's build, through the page.
- `BrowserPage.cpp`: the page, as the platform reaches it, and its local
  storage, in the browser's build.
- `BrowserPage.h`: what the platform's own files ask of the page, in the
  browser's build.
- `CMakeLists.txt`: the platform's library, and in the browser's build the
  two sides of the assets, each a library of its own.
- `MainCallbacks.cpp`: SDL's main callbacks.
- `MakePage.cmake`: makes the page's folder around the program, in the
  browser's build.
- `Page.cmake`: where the game's files are in the page, and the function
  that makes the game the page, in the browser's build.
- `Page.html`: the game's own page, from which index.html is made.
- `Page.js`: the page's script, which index.html holds, and the
  platform's browser side asks.
- `Pointer.cpp`: when the pointer leaves, and a finger's release told
  from its touch being called off.
- `Pointer.h`: a mouse and a finger as one pointer, and a finger's
  release held back until SDL says whether it lifted.
- `Saves.cpp`: saving, reading and renaming text in the saves folder, or
  in a browser, the page's local storage.
- `Saves.h`: the saves folder, and saving, reading and setting aside a
  file in it.
- `Window.cpp`: the window, opened and letterboxed.
- `Window.h`: the game's window and its renderer.
