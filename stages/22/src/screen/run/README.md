# src/screen/run

## What It Does

The run's screens, from Chapter 16, in the namespace `screen::run`: the
title, the map, the cards offered after a fight, the camp, the trader, a
cache, the discoveries, a fight's end and the run's end, with its
expedition log. Each is made of buttons, as `ButtonScreen.h` says, and a
click on one asks the game for a choice, or to go somewhere. A run's fights
are shown on the card table, through the fight screen in `screen/debug`.
From Chapter 22's review, the deck picker and the trader's wares show a
page at a time when there are more than fit, and `drawProblem()` and the
title say when the last save failed.

The run's own events play through `screen::run::RunCues`, in `RunSound.h`,
which passes over a fight's, from its start to its end, as `inFight()`
tells them, so a find that wakes as the hero arrives at a place plays as
the run's own: the game has it hear the run as each choice is
made on the run's screens, and as each of them is drawn, so what a fight's
end brought plays as the screen that shows it does. `placeOf()` says whose
music plays where the hero is. The title changes the two volumes, in steps
of 10, as `Volumes.h` says, and the game keeps them in the saves folder, as
`settings.txt`.

## What It May Use

What every screen may, as the screen part's README says: the rules'
shared headers, `screen/draw`, `sound`, `platform` and SDL, but never
SDL's drawing.

## Where to Start Reading

`ButtonScreen.h`, what every one of these screens is made of, and
`RunDraw.h`, what they draw with. Then `EndScreens.h`, the title and the
screens around the places, `MapScreen.h`, and `PlaceScreens.h`, the
places' screens. `RunSound.h` and `Volumes.h` are what they play.

## Its Files

- `ButtonScreen.cpp`: a screen of buttons, and the deck picker.
- `ButtonScreen.h`: what the run's screens share.
- `CMakeLists.txt`: the run's screens' files, in the screen part's library.
- `EndScreens.cpp`: the title, a cache, a fight's end and the run's end.
- `EndScreens.h`: the screens around the places.
- `MapScreen.cpp`: the map, drawn and clicked.
- `MapScreen.h`: the map.
- `PlaceScreens.h`: the places' screens.
- `RewardCamp.cpp`: the cards offered, and the camp.
- `RunDraw.cpp`: the bar, buttons, cards and an outcome's lines.
- `RunDraw.h`: the drawing the run's screens share.
- `RunSound.cpp`: the hero's place's music, and the run's cues.
- `RunSound.h`: what the run's screens play.
- `TraderDiscovery.cpp`: the trader, and the discoveries.
- `Volumes.cpp`: the volumes, changed, written and read.
- `Volumes.h`: the two volumes.
