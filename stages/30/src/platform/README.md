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
saves keep only `run.txt` and `settings.txt`, and from Chapter 30
`expeditions.txt`, as `keeps()` says: any other name is saved, read and
renamed by nothing, saying so. A browser keeps them in the page's local
storage, from Chapter 24, as below.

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

From Chapter 30, as `docs/SHIP.md` says, `Saves.h`, now a shared header,
saves off the game's thread on Windows, in `SaveQueue.cpp`: a thread of
the platform's own, started with the first save asked for, writes them
one at a time, in order, each as `saveTextIn()` does, a save still waiting
when a newer one of its file is asked for being Replaced, and the line
`said` going in SDL's log once a save is Kept. In a browser, with no
thread, each is written as it's asked for, unless the saves are held.
`SDL_AppQuit()` calls `finishSaves()`, so closing waits for the last.
`Crash.h`, a shared header, writes a crash log, in `Crash.cpp`: from
`watchForCrashes()`, which the main callbacks call first, an exception
nothing caught or a fault writes crash.txt in the saves folder from the
game's last notes, and the game closes with 3, as below; in a browser
nothing is watched. From
Chapter 30 too, the main callbacks answer the release check, as
`docs/SHIP.md` says: with WICKDOWN_TITLE_CHECK set to 1, read once as the
program starts, they close the game at the title's first frame, as
`App::shows()` says, with 0, or with 1 after 10 seconds of anything else;
and with WICKDOWN_CRASH_CHECK, they throw an error nothing expects there.
A browser keeps the expedition log, expeditions.txt, too, as `keeps()`
says. From Chapter 30's seams, on Windows, the main callbacks make the
program's folder, as `SDL_GetBasePath()` gives it, the working folder as
it starts, right after `watchForCrashes()`, so the windows-release build,
which names its data, font, pictures and sounds from there, finds them
wherever the release's folder is copied, however it's started; Debug,
which names the project's own in full, reads them as before. The
`windows-release` build's runtime is inside each program, as the root
`CMakeLists.txt` says. What goes wrong with a save, as `saveTextIn()` says
it, names a file in the program's folder from there, as saves\run.txt, as
the crash log names one, by `withoutFolder()` in `ProgramFolder.h`, which
`Crash.cpp` and `Saves.cpp` share, so the title and the settings screen,
which say it, name no folder of the player's beyond the program's, and say
it in a line or two, and from Part 6's review, so does a rename that
fails, as enameIn() says it.

From Part 6's review, the crash log is written so a crash can't stop it:
`noteForCrash()` makes the log's text ready each time the game takes
notes, while it's well, and on Windows a fault, through Windows' own
`SetUnhandledExceptionFilter()`, on any thread, or `abort()`, only writes
that text out, with `CreateFileW()` and `WriteFile()`, allocating and
locking nothing, and closes the game with 3, a second thread that crashes
meanwhile waiting at most two seconds for it. An exception nothing caught
keeps a path of its own, through `std::set_terminate()`, writing the same
text whole, as `saveTextIn()` writes a file. The log never carries what an
exception says: an error the game raises itself is a `GameError`, in
`GameError.h`, named by its fixed words, and any other is "an
unexpected error". The release check asks more of the main callbacks, read once as
the program starts, as `docs/SHIP.md` says: WICKDOWN_CRASH_CHECK set to 1
raises the crash check's `GameError` at the title's first frame, to fault a
real fault there, to other an error the game didn't raise, whose words
name a private path, and to practice the crash check's error once the
app's `startCheckFight()` has begun the practice fight the check knows;
and WICKDOWN_LOAD_CHECK set to 1 loads every picture and sound the game
loads after its title, as the app's `filesToLoad()` names them, closing
with 0 if all loaded, or with 1, naming each that didn't in SDL's log. And on an
ordinary quit, on Windows, `SDL_AppQuit()` calls the app's `closing()`
first, with the window still open, so the game can wait for its last save
and say if it failed, as `docs/SHIP.md` says.

## What It May Use

SDL, and nothing of the game's other parts. From Chapter 24, in its
browser side only, Emscripten's own headers, such as `emscripten.h`, and
from Part 6's review, on Windows, in its crash log only, Windows' own,
`windows.h`, as the include check allows.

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
- `Crash.cpp`: from Chapter 30, the crash log, written as the game
  crashes, and found at the next start.
- `Crash.h`: from Chapter 30, the crash log. A shared header.
- `GameError.h`: from Part 6's review, an error the game raises itself,
  which a crash log names by its fixed words.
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
- `ProgramFolder.cpp`: from Chapter 30's seams, the program's folder taken
  out of what the platform says.
- `ProgramFolder.h`: from Chapter 30's seams, the program's folder, and
  what the platform says named from it.
- `SaveQueue.cpp`: from Chapter 30, the saves asked for, written off the
  game's thread.
- `Saves.cpp`: saving, reading and renaming text in the saves folder, or
  in a browser, the page's local storage.
- `Saves.h`: the saves folder, and saving, reading and setting aside a
  file in it, from Chapter 30 off the game's thread. A shared header.
- `Window.cpp`: the window, opened and letterboxed.
- `Window.h`: the game's window and its renderer.
