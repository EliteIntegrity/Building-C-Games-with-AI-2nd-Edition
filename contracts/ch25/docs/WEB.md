# The Web Build

How the game is built for a browser, what the page carries, what it must meet, and what's the web's to change. It's the owner's contract, from Chapter 24, beside `docs/PLATFORM.md`, which says how the game behaves there.

## Building It

The web build uses Emscripten 7.0.0, which turns the same C++ into code a browser runs. It's built through presets of its own, `web` among them, kept in `web/WebPresets.json`, which `CMakePresets.json` includes. They're kept apart because the one command builds every preset in `CMakePresets.json` itself, and the web's need Emscripten's environment started first. Chapter 25 teaches the one command to start it. The game is built as a page, and the tests and the runner are built to run in Node, which Chapter 25 runs.

The web build treats warnings as errors, as the Windows build does. It turns off only clang's two warnings about a designated initializer that leaves a field out, which the tests do on purpose.

SDL3 and SDL3_ttf come from Emscripten's own ports. SDL3_mixer is built from the copy of its source in `third_party`, as on Windows, with the same decoders. Nothing new is downloaded without the owner's word, as `AGENTS.md` says.

## The Page

The page is the game's own, not Emscripten's default one with its banner. Its title is "Wickdown". The game's canvas fills the page, at any size and as the size changes, so the game's own scaling and the note to turn both work. While the download arrives, the page shows how far it has got.

## What It Carries

- **Before the title:** the code and the data, the fonts and the sounds, and the title's painting and music. All of it comes to no more than 15 MB, as a web server sends it, compressed with gzip. A script in the project measures it, so the number is never a guess.
- **The paintings,** as smaller copies, made by a script in the project from the full ones, at the most a 4K screen shows them: three screen pixels to a game unit, and never bigger than the painting. They're in a form the browser decodes itself, so no new library is needed. The script makes them, and they're committed beside the full ones, so a reader without the script's tools still has them.
- **The music,** each place's as the caver reaches it, the title's first.
- **The sounds,** as compressed copies, made the same way.
- **What's drawn,** only. Pictures that aren't shown are let go, since a phone can't spare the memory the paintings take on Windows.

## What's the Web's

The web build follows the sync-then-patch rule. It takes the shared code as it is, and changes only what's the web's:

- the platform's browser side, in files it adds to `src/platform`, or in parts of the platform's files that only a browser build compiles
- the build's web parts: the `web` preset, and what CMake does only for Emscripten
- the page, and its files, in `web/`
- the scripts that make the web's copies of the assets, and the copies

The web build reaches the rest of the game only through the platform's interfaces, `Files.h`, `Assets.h` and `Browser.h`. It never stands in for SDL's own functions.

Everything else is shared, and belongs to the part it's in. When the web build needs a change to shared code, it doesn't make it. It writes the change up for the owner instead: what it needs, why, and how it showed the need. The owner decides, the part's change is made apart from the web's, and the web build takes it up when it's merged.

## Same Seed, Same Game

From Chapter 25. A record must play out the same on every computer, so a save, a replay and a bug report mean the same everywhere.

- **The tests and the runner in Node.** The `web` preset builds them, and every test case that passes on Windows passes in Node, as many of them, with the golden records replaying to the hashes beside them. The runner's checks run with the runner built for Node.
- **One command for both.** The one command builds and tests the Windows presets as before. Where Emscripten is installed, it also builds the web, runs its own checks and runs the tests and the runner in Node. Where it isn't, the one command says so plainly, and still ends with `PASSED` when Windows passes.
- **The same order everywhere.** The rules and the content use no container whose order differs between standard libraries, such as `std::unordered_map`, and no standard random distribution or shuffle, whose numbers differ too. A rule check, `same_order`, in a script of its own, names each use it finds in `src/rules` or `src/content`.
- **A replay in the browser.** The dev screen shows the hash of the fight in play, or of the run in a run. Its Replay plays the record again from the seed and says whether it comes to the same hash: "Replayed to the same hash", or "Replayed to" the hash it came to, and "not" the one it should have. So the browser's own replays can be checked by hand.
- **The phone.** The touch layout is tried in a phone-sized browser window that sends touches as a phone does: the device toolbar in Chrome's and Edge's developer tools, which any reader can try. No phone or home network is needed. The browser pane's phone view has a phone's size, but it sends the mouse's clicks, so it shows the layout and not the touch.

Where the tests in Node fail because of shared code, the fix belongs to that part's owner, as the sync-then-patch rule says. The builder writes it up and doesn't make it.

## Where It Runs

A local server on this computer serves the page, and the browser pane opens it, as the step 3 proof did. John plays it from the same server, in his own browser.

## What It's Judged By

- the title in the browser, after no more than 15 MB, measured
- a run played from the title to the boss
- a run saved, the page reloaded, and the run carried on
- sound from the first click, and full screen from the Full Screen button
- the note to turn, in a window taller than it's wide
- the Windows build exactly as it was, with the one command passing
