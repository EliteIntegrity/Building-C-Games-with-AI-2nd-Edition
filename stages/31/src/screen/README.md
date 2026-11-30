# src/screen

## What It Does

The screen part: every screen the game shows, each drawing only through
the canvas in `draw/Canvas.h` and playing only through the Sound in
`sound/Sound.h`, so a test can hand it the recording canvas and the
recording sound and check what it drew and played without a window. It
keeps apart what different builders work on, each folder with a namespace
of its own, so they never touch the same files or clash over a name:

- `src/screen/draw`, `screen::draw`: the drawing layer, a library of its
  own.
- `src/screen/debug`, `screen::debug`: the practice fights' screens: the
  choice of fight, the fight's door to the card table, its log, the dev
  screen and the list of the data's problems.
- `src/screen/run`, `screen::run`: the run's screens, from Chapter 16.
- `src/screen/table`, `screen::table`: the card table, from Chapter 17.

What every screen shares is here, at the top, in the namespace `screen`:
the words for a fight, which name its enemies, its events and the parts of
its numbers; the palette; which cue an event plays; the list of pictures;
and from playtest 4, how a button looks, in `Buttons.h`: one look in the
palette, leather with a brass edge and rivets, with a look of its own for
each state, ready, pointed at, pressed and not available, and from Part
6's look check, chosen, the one of a few that's set, lit with a bright
brass edge, as the settings draw their pace, which the card table, the
run's screens and the debug screens all draw their buttons with. The run's screens follow the pointer for it, in `Presser`. Each folder lists its own files, with
`target_sources(screen PRIVATE ...)`, in its own `CMakeLists.txt`, and so
do the tests' folders for the screens, `tests/screen/run` and
`tests/screen/table`, so a builder adds files without touching anyone
else's list.

The screens may include only the rules' shared headers, so the game hands
them what only the rules' own headers say: the choice's options, which
`src/game/FightOffer.cpp` makes from `rules/StarterFight.h`, the line
saying how a fight began, and `rules::eventLine()`, for the dev screen.
From Chapter 28, the words a player is told that the runner's show says
too are the words part's, in `src/words`, as `docs/WORDS.md` says: naming an
enemy, as in "left Drip Bat", is `words::enemyName()`, which the screens
call there, and its tests are in `tests/screen/EnemyNameTests.cpp`; the
card table's tips are its words; and the log's entry for a change to the
Light is `words::lightChangeWords()`.
The rest of the log's words are in `LogText.cpp` and `PartText.cpp`.

A screen that plays is a `screen::Audible`, in `Audible.h`, which the game
hands the real sound with `playThrough()`. Until it's handed one, it plays
through silence, so a test that doesn't listen needn't hand it one, and one
that does hands it a `RecordingSound`. Which cue an event plays is said
once, in `screen::eventCue()`, in `EventCue.h`, as `Cues.h` says it beside
each cue, and its tests, `tests/screen/EventCueTests.cpp`, hold it to those
words. Buttons play `UiClick`, a card picked up and put back `UiPickUp` and
`UiPutBack`, and the fight's log, the dev screen and the expedition log
`UiPage` as they open, and as they turn a page.

From Chapter 23, what a screen learns of where the game runs is in
`Device.h`, a shared header: a `screen::Device`, which the game hands it,
and nothing else, as `docs/PLATFORM.md` says, so no screen asks which
computer it's on, and a test can hand it either. Every screen is a
`screen::Pointed`, beside `Audible` for those that play, which a mouse and a
finger point at alike, and its `leave()`, which the game calls, puts away
what pointing explained or lit; no screen reads for itself that the pointer
has gone, or tells a finger from a mouse. `Device.h` also says when a phone
held upright shows only the note to turn it, and `Device.cpp` draws it. The
card table's long press, `table::LONG_PRESS`, is the contract's
`Pointed::LONG_PRESS_TIME`. From Part 4's review, every screen is a
`screen::Pressable` too, in `Pressable.h`, the screens' own: a `Pointed`
whose press can be called off, with `cancelPress()`, as the system calls
off a finger's touch, so nothing it began is clicked, dropped or played,
and a card being dragged goes back to the hand.

From Chapter 21, the game's pictures are listed in `Pictures.h`, a shared
header: each by its name, which is its file's path in `assets/pictures`
without its .png, as the Canvas names it, with its size in pixels and
whether it has a background, as the art orders give them. The caver,
`caver`, and the enemies, `enemies/<id>`, are figures cut out of their
backgrounds, standing on their pictures' bottom edges; the cards'
pictures, `cards/<id>`, the caves, `caves/upper`, `middle`, `deep` and
`boss`, and the title's, `title`, are painted to their edges. A mended card
shows its card's picture, as `cardPicture()` says, an enemy its own, as
`enemyPicture()` does, and a fight the cave `cavePicture()` names. A
screen that wants a picture to fill a box gives it a box of the picture's
shape, from its size in the list. A test hands the recording canvas
pictures with their sizes, with `addPicture()`, or every picture in the
list, with `giveEveryPicture()` in `tests/contracts/PictureFiles.h`, and
each Picture call records the box it was drawn in as `drawn`.

## What It May Use

From `rules`, the fronts of a fight and a run, Choice, Event, View and the
catalog, and only the rules' shared headers; from Chapter 28 `words`;
`screen/draw`; `sound`; `platform`; and SDL, but never SDL's drawing, as
the drawing check holds it to, and from Chapter 23 never
`platform/Browser.h`, as the include check holds it to. A screen's header names SDL's event as `union SDL_Event;` rather than
including SDL, so the tests can include it and still see nothing of SDL.

## Where to Start Reading

`Palette.h` and `Pictures.h`, which every screen draws with, and
`Device.h`, what every screen learns of where it runs, then
`Audible.h` and `EventCue.h`, how a screen plays, then the words:
`EventText.h`, `PartText.h` and `LogText.h`, with the words part's
`words/Words.h`. Then the folder for the job: the card table, in
`table/`, which shows every fight,
the run's screens, in `run/`, or the practice fights', in `debug/`, each
with its own README. The drawing layer, in `draw/`, comes first for a job
on how anything is drawn.

From Chapter 30, `Pace.h`, a shared header, is the card table's pace,
normal or fast, which the settings keep, as `docs/SHIP.md` says.

## Its Files

- `Audible.cpp`: playing through a Sound, or through silence.
- `Audible.h`: a screen that plays sounds.
- `Buttons.cpp`: drawing a button in its state.
- `Buttons.h`: how every screen draws a button.
- `CMakeLists.txt`: the screen part's library.
- `Device.cpp`: when a window shows only the note to turn a phone, and
  drawing it.
- `Device.h`: the device, the pointer every screen shares, and the note to
  turn a phone. A shared header.
- `EventCue.cpp`: each event's cue.
- `EventCue.h`: which cue an event plays.
- `EventText.cpp`: each event in words.
- `EventText.h`: what an event says in the list of what happened.
- `LogText.cpp`: the fight's log, made from its events.
- `LogText.h`: the fight's log as entries.
- `Pace.h`: from Chapter 30, the card table's pace. A shared header.
- `Palette.h`: the palette every screen draws with.
- `PartText.cpp`: statuses, parts and numbers in words.
- `PartText.h`: how the screens put numbers into words.
- `Pictures.cpp`: finding a picture, and which one a card, an enemy and a
  cave show.
- `Pictures.h`: the list of pictures. A shared header.
- `Pressable.h`: a screen whose press can be called off.
