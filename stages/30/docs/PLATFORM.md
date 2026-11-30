# Wickdown: The Platform

From Chapter 23, these are the rules for what changes when Wickdown runs in a browser, on a computer or a phone, rather than as a program on Windows, and for what stays the same. Windows plays exactly as it did before them, but for one key, F11, as "Full Screen" says. The browser's build itself is Chapter 24's, and this file is what it builds to. It's part of the contract, with `src/platform/Browser.h`, `src/screen/Device.h` and the tests in `tests/contracts/Chapter23Tests.cpp`, so it changes only with the owner's OK. What must be the same on Windows and in a browser, from Chapter 25, is in `docs/SAME.md`, and from Chapter 30 what shipping changes on each, the saves off the game's thread, the expedition log and the crash log among it, is in `docs/SHIP.md`.

## Who Knows Where It Runs

`platform::inBrowser()`, in `src/platform/Browser.h`, is the only place in the game that knows whether it runs in a browser. Nothing else tests what the program is built for. The platform asks it, to keep the saves where a browser keeps them, and the game asks it, as it starts, to make only the saves a browser keeps, as "The Saves" says, and to hand the screens their device: `screen::BROWSER_DEVICE` in a browser, and `screen::WINDOWS_DEVICE` on Windows. No screen, nothing in the drawing layer and nothing in the sound may include `Browser.h`, and the include check, `CheckIncludes.cmake`, holds them to that.

A `screen::Device`, in `src/screen/Device.h`, is all a screen learns of where it runs, so no screen asks which computer it's on, and a test can hand a screen either device, or one made up. It has four fields, each true or false as it is on Windows unless a browser changes it, so a Device made with none set is Windows', and each changes only what its own words say:

| Field | Windows | A browser | What it changes |
|---|---|---|---|
| `canQuit` | true | false | Whether Escape on the title closes the game |
| `fullScreenKey` | true | false | Whether F11 switches full screen, or the title has a Full Screen button |
| `soundWaitsForClick` | false | true | Whether the title opens in the Dark, waiting for the first click or key |
| `uprightNote` | false | true | Whether a window taller than it's wide shows only the note to turn the phone sideways |

A browser can't tell a phone from a computer for certain, so it's one device: a computer's browser shows the note too, while its window is taller than it's wide, and so the note says to make the window wider as well as to turn the phone. The game hands the title its device in `TitleInfo`, once, as it starts.

## The Saves

Every save is read and written through `src/platform/Saves.h`, on every device, and the views check holds the rest of the game to that. On Windows they're files in the saves folder, in the program's own folder, as before: `run.txt`, the run that Carry On reads, saved after every choice; `settings.txt`, the volumes, from Chapter 30 the card table's pace and full screen after them, and, from Chapter 28, the Field Journal after those, as `docs/JOURNAL.md` and `docs/SHIP.md` say; from Chapter 30, `expeditions.txt`, the expedition log, the newest 50 finished expeditions, as `game::EXPEDITIONS_SAVE` names it; `expedition-<seed>.txt`, each run's expedition log on its own; from Chapter 30, `crash.txt`, the log an error the game didn't expect leaves, and `last-crash.txt`, the one the next start has said where it is; `run-<seed>-version-<version>.txt`, a run from another version of the rules, set aside; `run-<seed>-dev-<choices>.txt`, the record so far that the dev screen saves; and the practice fights', `<foe>-<seed>.txt` once the fight is over, and `<foe>-<seed>-dev-<choices>.txt` from the dev screen.

From Chapter 30, on Windows, the platform writes each save off the game's thread, the newest of a file winning, and closing the game waits for the last write, as `docs/SHIP.md` says; in a browser a save is written as it's asked for, as before, since the page's storage answers at once.

A browser has no runner, so it keeps only three saves: `run.txt` and `settings.txt`, as `game::RUN_SAVE` and `game::SETTINGS_SAVE` name them, the second with the Field Journal in it, from Chapter 28, as on Windows, and from Chapter 30, `expeditions.txt`, the expedition log, as `game::EXPEDITIONS_SAVE` names it, so the expedition log's screen shows the same expeditions in a browser as on Windows. Each is an entry in the page's local storage, under its name, which answers at once, so the game reads them as it starts, as it does on Windows, and nothing waits. Each is written whole or not at all, so a save that fails leaves the one before it as it was, and says what went wrong, as on Windows, and the title and the run's screens say so, as they do there. The game makes none of the others in a browser, asking `platform::inBrowser()`:

- No expedition is saved on its own, as expedition-<seed>.txt. The run's end shows it, as it does everywhere, and from Chapter 30 the expedition log, `expeditions.txt`, keeps it with the others.
- A run from another version of the rules isn't set aside. The title says it can't be carried on, as it does on Windows, and offers a new expedition, which saves over it.
- No crash log is kept: a crash stops the page, as the browser's own tools show, as `docs/SHIP.md` says.
- The practice fights save nothing, and their notes say nothing of a save. The dev screen's Save, in a run's fight or a practice fight, says that a browser keeps no records, rather than saving one.

If anything asks it to all the same, the platform in a browser saves no other name: `saveText()` keeps nothing and says what went wrong, `loadText()` finds nothing, and `renameSaved()` renames nothing and says so. How it keeps the game's entries apart from another page's, and what `savesFolder()` gives there, is Chapter 24's.

## What the Device Allows

**Quitting.** On Windows, Escape on the title asks `Quit`, and the game closes. A page in a browser can't quit, so there Escape on the title asks nothing, and the platform's main callbacks never end the program, whatever an App asks, so the list of the data's problems, whose Escape closes the game on Windows, closes nothing either.

**Full screen.** On Windows, F11 switches the window between full screen and its window, on any screen, and the title has no button for it. This key is the one thing Windows gains from Chapter 23. A page may go full screen only at a click, so in a browser the title has a button, `FULL_SCREEN`, after its others, which asks `FullScreen`, and the game switches full screen on or off as it handles that click, since a page may only then. The browser's own keys for it do what they do there, and the game leaves them alone. From Chapter 30, the settings screen has a Full Screen button too, on every device, which asks `FullScreen` in the same way, as `docs/SHIP.md` says, and the title's volumes have gone to it.

**Sound.** On Windows the sound starts at once, and the title opens lit, with its music. A browser plays nothing before the first click or key, so there the title opens in the Dark: its painting lit at 0, its name and `LIGHT_THE_LAMP`, "Click to light the lamp", and no button. The first click, a press and its release, wherever each is, or the first key but Escape, asks `LightLamp`, plays nothing, and does nothing more. From Chapter 25, Escape isn't among them, since a browser doesn't count it as a person's input, so a page can't start its sound at it: on the title in the Dark it asks what Escape asks on the title, `Quit` on a device that can quit and nothing in a browser, and the title stays in the Dark, as `docs/SAME.md` says. The game then starts the sound and sets the title's mood, and that's the opening: the title lit, with its buttons, as on Windows, and its music coming in as each layer fades in. The title waits only once, as the program starts.

**A phone held upright.** On a device with `uprightNote`, while the window or page is taller than it's wide, as `showsUprightNote()` says from its size in pixels, the game draws only the note, with `drawUprightNote()`, in place of every screen: the screen filled, and `TURN_THE_PHONE`, "Turn your phone sideways, or make the window wider", across its middle in Huge text, wrapped into lines that fit across the screen, as the canvas wraps text. The screens get nothing until it's wide again: no event and no frame, but the screen that showed is told that the pointer has left, as the note appears. Nothing else stops: a fight's events play on, and the music with them.

## The Pointer

A mouse and a finger are one pointer. The platform turns SDL's mouse and touch events into the same press, move and release, at a point in game units, and no screen tells a finger from a mouse. The pointer is one finger at a time: while one is down, another is ignored.

- **A tap is a click**, a press and its release on the same thing, and a drag is a drag, whichever makes them. A finger points at nothing before it presses, so a screen never needs pointing before a click.
- **A long press explains what pointing explains.** Whatever pointing at something explains, on any screen, a press held on it for `Pointed::LONG_PRESS_TIME`, 450 milliseconds, without dragging, explains too, just as pointing does, since a finger can't point without pressing. Its release isn't a click. A long press on something that explains nothing is a click, as any press and release is. Today the card table explains, and any screen that comes to explain by pointing does the same.
- **When the pointer leaves**, because a finger lifts, after its release, or the mouse leaves the window or the page, or the phone turns upright, the game calls `leave()` on the screen that shows. Every screen is a `screen::Pointed`, which has it. The screen puts away whatever pointing explained, and lights no button, as though nothing had been pointed at, until the pointer moves or presses again. It ends no press under way, which only its release ends.

Nothing depends on hovering, as `docs/ARCHITECTURE.md` says.

## The Size

The game draws at 1280 by 720 game units on every device, as `platform::GAME_WIDTH` and `platform::GAME_HEIGHT` say, and the platform scales that to fit the window or the page, keeping its shape, with bars at the edges, again each time its size changes, a phone turned among them. Every point the pointer gives is in game units. In a browser, the game fills the page, which doesn't scroll, and the page's own zoom by a pinch or a double tap is off, so a long press and a drag are the game's.

## The Download

In a browser, the page shows the title after no more than 15 MB, counted as a web server sends it, compressed: the program, the data, the font, the title's painting and whatever else the title draws. The title's music, about 4 MB as delivered, is needed by the first click, which lights the lamp. Everything else loads as it's needed, such as each place's music as the hero arrives there, through the same names as on Windows, so no screen changes for it: a picture that hasn't arrived is drawn as missing, as `Canvas.h` draws one, and a sound that hasn't is silent, as `Sound.h` has it. Chapter 24 meets this, and measures it. As delivered, the pictures in `assets/pictures` come to about 155 MB, the music to 18 MB and the sounds to 6 MB, so the pictures, above all, can't all come first.

## The Tests

The contract's tests of the screens' side are in `tests/contracts/Chapter23Tests.cpp`, with real screens on the recording canvas: the title on each kind of device, and on made-up devices that change one field each; the note to turn a phone; a tap that does what a click does, on the title, the map and the card table; a long press that explains what pointing explains, and isn't a click; and a pointer that leaves, on the title, a run's screen and the card table. What the platform and the game do, which no test can reach, the next chapter's build is checked against by hand, in a browser, on a computer and a phone.
