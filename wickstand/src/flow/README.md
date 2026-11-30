# The Flow

`src/flow` is which screen is up and what each press does there: the title, the run, the cards, the pause screen, the run's end and the dev screen. It owns the current run, making a new one with a new seed each time, and runs the steps that are due each frame from the real time that has passed. It takes commands, never keys, so it never sees SDL, and everything it does can be tested with scripted commands and frame times. It also holds the save, the layout that drawing and clicking share, the pick's arc that the look draws and the bot reads, and what the device allows, since in a browser the game can't quit, plays no sound before a first press and hands records over as downloads.

## What It May Use

The rules and base. It doesn't link SDL.

## Its Front

`flow.h`, `commands.h`, `device.h`, `layout.h`, `save.h`, `arc.h`, `shown.h` and `crash.h`, which the look, the sound and the app use, as the bot's sight uses `arc.h` and `shown.h`, and the replay tool `crash.h`. None of them is in the contract.

## Where to Start Reading

1. `flow.h`: the `Flow` class, the `Moment`s it notes, and the dev screen's state.
2. `commands.h`: the commands it takes.
3. `flow.cpp`: `press`, which handles a command on each screen, and `advance`, which runs the steps that are due.
4. Then `dev.cpp` for the dev screen, `save.h` for the save, or `layout.h` for where things sit in the view.

## Its Files

- `flow.h` and `flow.cpp`: the flow itself, its presses, the pointer, the cards, the pause screen, the sound's switch, the steps that are due each frame, and the tally of a run that ends.
- `commands.h`: the commands, such as Confirm, Back, Pause, Card 1, Restart, Mute and Dev, so that a press means the same from the keyboard, a gamepad or the mouse.
- `device.h`: the `Device`, what the device the game is on allows, which the app fills in and the flow is made with.
- `dev.cpp`: the dev screen's presses, the calls it makes on the run, and the record it asks the app to save.
- `layout.h` and `layout.cpp`: the 640 by 360 view, how it fits a window of any size, and where the cards sit in it.
- `arc.h` and `arc.cpp`: `pickArc`, the pick's arc as the screen shows it, aimed where the next swing goes, at the creature nearest within reach or the way the caver faces, and reaching and sweeping as the upgrades taken make the pick. The look draws it, and the bot reads its reach from it, so the two always agree. The rules' own stats, `statsFor`, aren't in their front, so a test holds `pickArc` to them at every level (as decision 24 does for the cards).
- `shown.h` and `shown.cpp`: what the screen shows of a run, which the look draws by and the bot sees by, so the two can't disagree: the view's corner, the lamp's place and its flicker's share, how far the eyes shine, when each creature's eyes blink, by the run's steps, what shows of a creature (`glimpseOf`), and whether any of a tell's ring is on the view (`ringShows`). `leastDrawn` gives the least that the flicker and the shake always show, which the bot is held to (decision 35).
- `save.h` and `save.cpp`: the save, what's kept between sessions, and its text, written and read back.
- `crash.h` and `crash.cpp`: a crash log's text, which the app writes out in the saves folder when an error the game didn't expect ends it: a `ReadyLog`, which the flow keeps ready after every call on the run that finishes, given one by `keepLogReady`, and hands out, in pieces, with nothing allocated, so that a fault may write it; `writeCrashLog`, which makes the same text at once, for the tests; `crashLogWhole`, which says whether a log ends with its line "the crash log is whole"; and `recordInCrashLog`, which the replay tool reads it by, only once it's whole. What went wrong is only ever one of the game's own phrases, `kUnexpectedError`, `kFaultError` and `kTerminateError`, never an error's own words. The flow also keeps where the last session's crash log is, `tellCrash` and `crashTold`, for the title to say. Its tests are `tests/flow_crash_tests.cpp`.

## How It Behaves

- **The steps.** `steps()` counts the steps the current run has taken, held ones and all, as its record does, which the dev screen shows and the eyes on the screen blink by. Given the real time since the last frame, `advance` runs as many steps as are due, unless the run is held, by the cards, the pause screen or the dev screen. Time that passes while the run is held is dropped, not caught up, and a frame runs no more than a quarter of a second's steps, so a long stall, such as a breakpoint, drops time too.
- **The keys, as commands.** Any key lights the lamp on the title. In play, Esc or P pauses, even over the cards, and on the pause screen Esc quits, Enter or P goes on and R starts again in a new chamber. On the title and after a run has ended, Esc quits. M turns the sound off or on from any screen but the dev screen. The run pauses itself when the window loses focus, through `pauseIfPlaying`.
- **The screens' timing.** The cards ignore presses for 0.4 seconds. After a fall or a win, the scene of the run's end plays, and the results come 3.4 seconds after a fall, or 4.5 after a win, as `resultsUp` says, though Enter after the first second skips ahead to them. The flow times them, and the look draws by its clocks: the view drifts up over a second, `resultsFor`, and then their words fade in over 0.4 seconds, `wordsFor`, once the scene has settled by the run's own steps, after a fall the lamp out and after a win its light swelled, however the frames come. Once the words are in full, `canGoAgain`, Enter goes again, into a new chamber with its lamp lit, so one press never both skips ahead and goes again. Only Enter does either: Space is `Command::Choose`, which does as Confirm does everywhere but at a run's end. Back quits throughout, where the game can (decisions 36 and 38 in `docs/DECISIONS.md`).
- **The moments.** The flow notes what only the menus know of, a card moved or taken, the run paused or going on, and the sound turned off or on, as the `Moment`s in `flow.h`. `moments()` hands over the last frame's, as `events()` does the run's events. The look shows the sound's two as the note at the foot of the view, and the sound plays the rest.
- **What the device allows.** The flow is made with a `Device`, from the app, and never asks which computer it's on. Where the device can't quit, Back never quits. Where no sound may play before a first press, as in a browser, `soundWaits` says so until a key or a click comes that lets the sound start, for the title to ask for one, and that press starts the sound and does nothing more, not even lighting the lamp. The app says with each press whether it lets the sound start, as `press` and `point` take it: in a browser, only a press the browser counts as the player's own does, which Escape doesn't, and one that doesn't does nothing at all while the sound waits (decision 30). `soundMayStart` tells the app when it may open the speakers. With the sound off in the save, nothing waits, so the first press lights the lamp. On every device, the dev screen's last line asks the app for the record, which saves it beside the game, or, where the device's `recordsDownload` says so, as in a browser, hands it to the player as a download (decision 28). The flow's shorthand, `Flow(seed, canQuit)`, makes a device that allows everything but, perhaps, quitting, for the tests, the sound's front's among them (decision 26).
- **A hidden page.** A browser sends no frames while its page is hidden, and the app pauses the run when SDL says it's hidden, so the minute away is dropped, as any time is while the run is paused, and going on runs only the next frame's steps. SDL can hand over the page's being hidden, its being shown and the player's P all before one frame, so the first frame after the run was paused drops all its time, even if the run has gone on since (decision 30). Even unpaused, a frame never runs more than a quarter of a second's.
- **The save** is the best time, in whole seconds, the runs won and whether the sound is off, as a few lines of text that name the game's version. A run that ends by a fall or a win is tallied in it once, and the flow flags it as changed, for the app to write. `save.h` says what the save's lines are and how a save of this version, an older one, a newer one and a damaged one are each read (decision 21), and `mergeSave` applies one session's changes to a save another wrote meanwhile, as a second tab may have (decision 29).

## The Dev Screen

The dev screen is for us, not the player, and shrinks a bug found in play to a seed and a record.

- F1 brings it up over any screen and takes it down again, as Esc does. While it's up, the run is held and every press goes to it.
- It shows the seed, the steps the run has taken, the time on its clock, its fingerprint, and how many crawlers, bats and sparks are out.
- Up and Down pick a line, Left and Right change it, and Enter does it: set the caver's health, 5 at a time; give a level of any upgrade; skip the clock ahead to a time, 15 seconds a notch from the first ring's, 2:30; or save the record so far. The first three work only while the run is being played and no cards are up.
- Each of its commands is a call on the run, so the record keeps it (see `src/rules/README.md`). Its last line asks the app to save the record, under a name of its seed, its steps and its calls, from `recordName`, so that no save overwrites a different record.

## Its Tests

- `tests/flow_tests.cpp`, the flow and the layout; `tests/flow_arc_tests.cpp`, the pick's arc against the rules' stats and the pick's own swing; `tests/flow_card_tests.cpp`, the cards; `tests/flow_dev_tests.cpp`, the dev screen; `tests/flow_device_tests.cpp`, what the flow does by what its device allows, presses that do or don't let the sound start, and a minute away from a hidden page, gone on with before the next frame or not; `tests/flow_pause_tests.cpp`, the pause screen; and `tests/flow_save_tests.cpp`, the save's text, one session's changes merged onto another's save, and the flow keeping it.
- They share the helpers in `tests/flow_scripts.h`, which has the two devices they try, `kAllowsAll` and `kLikeABrowser`. The flow takes the numbers its runs play by as well as a seed, so a test can reach the cards in a few seconds of play with changed numbers, as `quickCards()` does.
- The app's tests of the save files it reads, writes and sets aside are the app's, in `tests/app_save_tests.cpp`.
