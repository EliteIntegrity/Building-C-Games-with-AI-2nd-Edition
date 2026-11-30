# src/game

## What It Does

The game program, `Wickdown.exe`, in the namespace `game`, which wires the
parts together. `RunGame`, from Chapter 16, is a whole run: it starts at
the title, which offers a new expedition, to carry on the saved run, or the
practice fights, and from there it makes the choices the run's screens ask
for, shows each screen in turn, and saves the run after every choice, in
`run.txt` in the saves folder, as `RunSave.h` names it. From Chapter 22's
review, a save from another version of the rules is set aside before any
of its choices is made, renamed run-<seed>-version-<its version>.txt, and
the title says so and offers a new expedition, as `screen::run::savedRun()`
makes it out from Part 5's review, which our tests ask too, the game doing
only the renaming, and putting what the title says of the save in SDL's
log, which a browser shows in its console; and a save that fails says
so on the title and along the foot of every run screen. `game::DebugFight`
is the practice fights: it keeps the fight, makes the choices the screens
ask for, starts fights and saves them, as the runner's README says, from
Part 5's review with the data's fingerprint in each save's record.
`ProblemApp` shows the data's problems, in place of everything else, when
the data files have any, under the note `screen::debug::problemNote()`
gives for the device: in a browser, to fix the data and reload the page. From Chapter 25, each save of the run that's kept
says the run's hash in SDL's log, "Saved the run, with the hash" and its
16 hexadecimal digits, as the runner prints it, which a browser shows in
its console, so a run saved in a browser replays on Windows to the hash
the browser had, as "The Same Records" in `docs/SAME.md` says.

From Chapter 23, both apps are `DeviceApp`s, which ask
`platform::inBrowser()` once, as the game starts, for the `screen::Device`
the title is handed and for the saves the game makes, and do what the
device needs for every screen, as `docs/PLATFORM.md` says: F11 switches
full screen where the device has a key for it; the screen that shows is
told when the pointer leaves, with `leave()`, and from Part 4's review,
when the platform says a finger's touch was called off, that its press is,
with `cancelPress()`, as every `screen::Pressable` has; and on a device
with the upright note, a window taller than it's wide shows only the note,
and the screens get nothing until it's wide again. Each tells the platform
what its last frame showed, with `shows()`, so the page in a browser
fetches what comes later only once the title shows, and starts its audio
only at a click or key on the title in the Dark. `RunGame` acts on the title's
`Quit`, `FullScreen` and `LightLamp`, starting the sound only at
`LightLamp` where the sound waits for it, and in a browser makes only
`run.txt`, `settings.txt` and from Chapter 30 `expeditions.txt`: no
expedition on its own, no run set aside, and no record from the dev
screen, whose Save says `NO_RECORDS` instead, in a run or in the practice
fights, which save nothing there.

The game sets the mood every frame, in `RunGameSound.cpp`: the title's at
full Light; in a run, the place's where the hero is, by
`screen::run::placeOf()`, at the Light the card table shows in a fight,
with its log or the dev screen over it, and at the lamp's level elsewhere;
and in the practice fights, the upper caves' at the table's Light. From
Part 4's review, a fight on the card table plays on every frame there, as
`FightScreen::playOn()` does, whether it's drawn or the note to turn a
phone shows in its place, so the mood follows it either way; and the
title is told when its music is still on its way. It hands every screen
the real sound, and the volumes to it with `MixerSound::setVolumes()`, as
the title set them until Chapter 30, and the settings screen does from
then, and keeps them in the saves folder, the title saying so until a
keeping works, if one fails, and from Chapter 30 the settings screen too.

From Chapter 28, the game keeps the Field Journal, `words::Journal`, as
`docs/JOURNAL.md` says: it reads it from `settings.txt`, after the volumes,
as it starts, and notes in it every choice that starts a fight or is made
in one, in `RunGame::choose()` for a run and in `DebugFight` for the
practice fights, from a fight's first View as it starts. After each choice
that put anything new in it, and whenever the volumes change, it keeps the
settings whole, with `screen::run::settingsText()`, and a keeping that
fails says so on the title until one works, as the volumes' did. It hands
both card tables the journal once, with `FightScreen::keepJournal()`, and
the title's Field Journal button shows `screen::run::JournalScreen`, whose
Back, and Escape, go back to the title, with the title's mood.

The game loads the data files from `data/`, as `DATA_DIR`, as the content
part's README says. It finds Roboto Mono in `third_party/RobotoMono`, as
`FONT_DIR`, and stops before it opens its window, saying why in SDL's log,
if it can't open it; its pictures in `assets/pictures`, as `PICTURES_DIR`,
where every picture in `src/screen/Pictures.h` is, a picture that isn't
there being a labeled box; and its sounds and music in `assets`, as
`ASSETS_DIR`, playing on without any it can't open, saying which in SDL's
log. So a Debug build needs this folder where it was built. From Chapter
30's seams, as the owner decided, the `windows-release` build, the one
that ships, names them from the program's folder instead, as `data`,
`font`, `assets/pictures` and `assets`, which the platform makes the
working folder as the game starts, so it runs from a folder laid out as
`tools/release.ps1` lays the release out, wherever that folder is, and
not from its build folder, which has none of them.

## What It May Use

Every part: `rules`, `content`, from Chapter 28 `words`, `platform`,
`sound`, `screen/draw` and `screen`, and SDL. It never draws with SDL
itself, as the drawing check holds it to: its apps are `CanvasApp`s, which
draw through the real canvas.

## Where to Start Reading

`main.cpp`, which loads the data and makes the app, then `DeviceApp.h`,
what every app does on its device, then `RunGame.h` and `RunGame.cpp`,
with its saves in `RunGameSaves.cpp` and `RunSave.h`, its screens in
`RunGameScreens.cpp`, and its sound in `RunGameSound.cpp`. `DebugFight.h` is the practice fights, with
`FightOffer.h`, what their choice offers.

From Chapter 30's contract, as `docs/SHIP.md` says, every save the game
makes is in `RunGameSaves.cpp` and `DebugFightSaves.cpp`, moved there
unchanged so the shipping side's builder owned them, and `Version.h`, a
shared header, is the game's version, `game::VERSION`, which the screens,
the runner and the tests may include, and nothing else of the game. The
game asks for each save with `platform::saveSoon()`, which never waits,
and follows them every frame, with `followSaves()`, so the title, the run's
screens and the settings screen say what went wrong once a save of theirs
has failed, and from Chapter 30's seams, the practice fights' notes too,
with `DebugFight::followSaves()`. It reads the expedition log as it starts,
with `loadExpeditions()`, and adds each run that ends to it, in
`saveRun()`, for the expedition log's screen. It tells the platform what's
in play, for a crash log, with `noteForCrash()`, in `RunSave.h`: the run
Carry On would play, as it starts and whenever the title shows, and a
run's record after every choice; and from Chapter 30's seams, from
`DebugFight.cpp`, a practice fight's, with `fightRecord()`, as it starts,
after each choice and each card taken back, and as it's over, and nothing
once it's left. The title says where the last crash's log is, as
`TitleInfo::crash`, from `platform::crashLeft()`.

From Part 6's review, the game notes a choice for a crash log as soon as
the rules have it, before its save is asked for, or the Field Journal
notes it. An expedition log whose save failed says so, as a run's save
does, and is tried again with the next save; and as the game starts, a
finished run in run.txt that the log lacks is added to it, by
`screen::run::withFinishedRun()`. As the game closes as the player asked,
`RunGame::closing()` waits for the run's last save, and if it failed, says
so in SDL's log and in SDL's own box, with Try Again and Leave, by
`screen::run::settleLastSave()`. For the release check alone,
`RunGameChecks.cpp` names every picture and sound the game loads after
its title, for the platform's load check, and starts the practice fight
the crash check knows, as
`docs/SHIP.md` says.

## Its Files

- `CMakeLists.txt`: the game program, `Wickdown.exe`.
- `DebugFight.cpp`: the practice fights' keys, clicks and fights.
- `DebugFightSaves.cpp`: from Chapter 30's split, the practice fights'
  saves.
- `DebugFight.h`: the practice fights.
- `DeviceApp.cpp`: what the device needs, for every screen.
- `DeviceApp.h`: the game's apps on their device.
- `FightOffer.cpp`: the choice of fight's options, and the fight chosen.
- `FightOffer.h`: what the choice of fight offers.
- `ProblemApp.cpp`: showing the data's problems.
- `ProblemApp.h`: the game when it can't start.
- `RunGame.cpp`: a whole run, screen by screen.
- `RunGame.h`: the game: a whole run.
- `RunGameChecks.cpp`: from Part 6's review, what the game does for the
  release check alone.
- `RunGameSaves.cpp`: the run's saves, and from Chapter 30's split every
  other save the game makes, and from Part 6's review the run's last save
  as the game closes.
- `RunGameScreens.cpp`: which screen shows, and drawing it.
- `RunGameSound.cpp`: the run's sound, mood and volumes.
- `RunSave.cpp`: whether a run is over.
- `RunSave.h`: the names of the run's files in the saves folder.
- `Version.h`: from Chapter 30, the game's version. A shared header.
- `main.cpp`: the game's start.
