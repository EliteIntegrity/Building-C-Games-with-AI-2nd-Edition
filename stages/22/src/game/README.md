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
the title says so and offers a new expedition; and a save that fails says
so on the title and along the foot of every run screen. `game::DebugFight`
is the practice fights: it keeps the fight, makes the choices the screens
ask for, starts fights and saves them, as the runner's README says.
`ProblemApp` shows the data's problems, in place of everything else, when
the data files have any.

The game sets the mood every frame, in `RunGameSound.cpp`: the title's at
full Light; in a run, the place's where the hero is, by
`screen::run::placeOf()`, at the Light the card table shows in a fight,
with its log or the dev screen over it, and at the lamp's level elsewhere;
and in the practice fights, the upper caves' at the table's Light. It hands
every screen the real sound, and the volumes the title sets to it with
`MixerSound::setVolumes()`, and keeps them in the saves folder.

The game loads the data files from `data/`, as `DATA_DIR`, as the content
part's README says. It finds Roboto Mono in `third_party/RobotoMono`, as
`FONT_DIR`, and stops before it opens its window, saying why in SDL's log,
if it can't open it; its pictures in `assets/pictures`, as `PICTURES_DIR`,
where every picture in `src/screen/Pictures.h` is, a picture that isn't
there being a labeled box; and its sounds and music in `assets`, as
`ASSETS_DIR`, playing on without any it can't open, saying which in SDL's
log. So the game needs this folder where it was built, and shipping it, in
Chapter 29, means giving it a copy of its own.

## What It May Use

Every part: `rules`, `content`, `platform`, `sound`, `screen/draw` and
`screen`, and SDL. It never draws with SDL itself, as the drawing check
holds it to: its apps are `CanvasApp`s, which draw through the real canvas.

## Where to Start Reading

`main.cpp`, which loads the data and makes the app, then `RunGame.h` and
`RunGame.cpp`, with its saves in `RunGameSaves.cpp` and `RunSave.h` and its
sound in `RunGameSound.cpp`. `DebugFight.h` is the practice fights, with
`FightOffer.h`, what their choice offers.

## Its Files

- `CMakeLists.txt`: the game program, `Wickdown.exe`.
- `DebugFight.cpp`: the practice fights' keys, clicks, fights and saves.
- `DebugFight.h`: the practice fights.
- `FightOffer.cpp`: the choice of fight's options, and the fight chosen.
- `FightOffer.h`: what the choice of fight offers.
- `ProblemApp.cpp`: showing the data's problems.
- `ProblemApp.h`: the game when it can't start.
- `RunGame.cpp`: a whole run, screen by screen.
- `RunGame.h`: the game: a whole run.
- `RunGameSaves.cpp`: the run's saves.
- `RunGameSound.cpp`: the run's sound, mood and volumes.
- `RunSave.cpp`: whether a run is over.
- `RunSave.h`: the names of the run's files in the saves folder.
- `main.cpp`: the game's start.
