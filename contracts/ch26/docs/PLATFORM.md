# The Platform

Where the game meets the computer it runs on, and what changes between a program of its own and a page in a browser. It's the owner's contract, from Chapter 23. Chapter 23 made the interface, the Windows side and the screens' side, and Chapter 24 the browser's side.

## The Two Ways the Game Runs

| | On Windows | In a browser |
|---|---|---|
| What it is | A program, `Wickdown.exe`, with its data and assets beside it | A page, with its data and assets packed into its download |
| Saves | Files in the `saves` folder beside the program | Entries in the browser's own storage |
| Quitting | The title's Quit button, or Escape | Closing the page, so there's no Quit |
| Full screen | Alt+Enter | The title's Full Screen button |
| Sound | From the start | From the first click or key, as browsers require |
| The pointer | The mouse, or a finger on a touch screen | The mouse, or a finger |
| A window taller than it's wide | Plays as any other, with bars | Shows a note to turn the phone |

## Saves

Every save the game writes or reads goes through `src/platform/Files.h`, by its name in the `saves` folder. It writes with `saveTexts()` and `saveText()`, and reads with `loadText()`. Nothing else in the game writes a file, and nothing else reads one but the game's own data and assets, which the browser has packed.

On Windows a save is a file beside the program, as before. In the browser it's an entry in the browser's own storage, under its folder and name, and the storage must answer at once, since the game reads its saves as it starts. The game saves only two there: the run that Carry On reads, `run.save`, and the settings. A browser has no runner, so in the browser the game doesn't save the records kept for the runner or the dev screen's run so far, and says nothing about them.

**A save that fails loses nothing the caver can still play.** A browser can refuse to store anything, and a folder beside the program can refuse to be written. Either way the run goes on, and going back to the title keeps it, so Carry On carries it on until the game closes. The title says that it isn't saved for another visit. Once a save succeeds again, Carry On reads the save, as before.

**The saves check** is a rule check, `saves`, in `tests/RuleChecks.cmake`, which CTest runs as it runs the others, with cases of its own that show what it catches. It fails when a file in `src` outside `src/platform` and `src/runner` does any of these, and names each place it finds:

- calls one of SDL's functions that read or write files:
  - `SDL_LoadFile`, `SDL_SaveFile` or `SDL_IOFromFile`
  - `SDL_CopyFile`, `SDL_RenamePath`, `SDL_RemovePath` or `SDL_CreateDirectory`
  - `SDL_SaveBMP`, or any of SDL's storage functions, whose names have `Storage` in them
- calls one of the C library's file functions, whatever its mode: `fopen`, `fopen_s`, `_wfopen`, `_wfopen_s` or `freopen`
- makes a C++ file stream that can write: an `ofstream`, a `wofstream`, an `fstream` or a `wfstream`, or one of their `basic_` forms
- changes the disk through `std::filesystem`, with `rename`, `remove`, `remove_all`, `copy`, `copy_file`, `create_directory`, `create_directories` or `resize_file`

Reading the game's data and assets with `std::ifstream`, or with SDL's loaders of pictures, fonts and sounds, stays allowed. That's how the content part, the runner and the screens read theirs.

The runner is left out from Chapter 26. It's a tool for this computer that never runs in a page, so it writes its batches' files itself, as `docs/BOT.md` says.

## Assets

The game's pictures, sounds and music are read through `src/platform/Assets.h`, by their paths in the assets folder. On Windows they're there from the start. In a browser they arrive as the page fetches them, so a part that reads one asks whether it's ready, does without it until it is, and looks again. A picture drawn before it arrives shows as the box it shows when there's no file, and a place's music starts once it arrives. Pictures that aren't being drawn are let go. Nothing in the game stands in for SDL's own functions to do any of this.

## What the Device Allows

The screens are told what the computer allows in a `screen::Device`, from `src/screen/Device.h`. So no screen asks which computer it's on, and the tests can try both. The game fills it in from `platform::inBrowser()`, in `src/platform/Browser.h`, the only place in the game that knows, and hands it to the screens that need it.

On Windows it's as a `Device` starts: the game can quit, Alt+Enter switches full screen, sound needs no click, and the window can be any shape. In the browser none of those holds, and the title changes:

- **Where the game can't quit,** the title has no Quit button, and Escape quits nothing, on the title or any other screen. It still closes the question about replacing a saved run, as it does on Windows.
- **Where there's no full-screen key,** the title has a Full Screen button where Quit was. It switches whether the game fills the screen, through the settings, and the platform follows the settings as soon as they change.
- **Where sound waits for a click,** the title opens in the Dark with the game's name and its ornament, and "Click to light the lamp" under them, and nothing else, and its lamp doesn't light. The first click anywhere, or the first key other than Escape, starts the opening and the title's music with it, and does nothing more. A browser plays nothing for Escape, so it doesn't count. From then on the title is as it is on Windows.

## The Pointer

A mouse and a finger are one pointer, in game units, as SDL gives them. A tap is a click, and a drag is a drag. Pointing at something on the card table explains it, and so does a long press, which a finger needs, since it can't point without pressing.

When the pointer leaves the screen, the screen is told, through `Screen::leave()`. That's when a finger lifts, and when the mouse leaves the window. Then nothing is pointed at, and anything explained by pointing is put away. Without it, the place a finger last touched would go on being pointed at, and its tip would show after every tap.

A touch that the browser or the system cancels is neither a tap nor a drop. What it pressed is let go without a click, and what it pointed at is put away, as when the pointer leaves.

## The Screen's Size

The game draws at 1280 by 720 game units, and scales that to fit the window or the page, with bars at the edges, at any size and as the size changes. On Windows that's all, whatever shape the window is, as a window snapped to half the screen or a monitor turned upright can make it. Where the device asks for it, as the browser does, a window taller than it is wide shows only a note: "Turn your phone sideways, or make the window wider". The screens get no presses, moves or keys until it's wide again.

## The Download

The browser's page shows the title after no more than 15 MB, as a web server sends it, compressed. The rest, such as each zone's music, loads as it's needed. That's Chapter 24's to meet.

## Where the Browser's Side Is

The browser's side of all of this is the web build's, as `docs/WEB.md` says. It's in the platform's browser files and the page, and it reaches the rest of the game only through `Files.h`, `Assets.h` and `Browser.h`.
