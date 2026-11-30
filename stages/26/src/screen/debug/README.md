# src/screen/debug

## What It Does

The practice fights' screens, and the screens over every fight, in the
namespace `screen::debug`: the choice of a practice fight, the fight
screen, which is the door to the card table, the fight's log, the dev
screen, and the list of the data's problems. They were the game's debug
screens until the run's screens and the card table took their places.

The choice of fight offers the Pale Crawler, two Drip Bats, the Tunnel
Worm or the Swarm Mother, with the starting deck or one of every card in
`data/cards.json`, and with one find from `data/finds.json`, or none. Each
choice stays as it was left for the next fight, and Start begins it.

In a fight, the Fight Log button, or L, opens the fight's log at any time,
during the fight or once it's over. It lists everything that's happened,
with each hit's and Guard's number explained from its parts, as in "The
right Drip Bat's Swoop: 3, plus 2 Might, makes 5. Your Guard stops 4, and
you lose 1." F1 opens the dev screen, for us rather than the player. It
shows the seed, which nothing else does while a fight is on, and every
event, just as the runner prints them. Its buttons give the hero any card
in the catalog, set your health or a living enemy's, and save the record so
far, as the runner's README says. Its commands are choices, so a fight's
record keeps them. Escape goes back to the fight from the log or the dev
screen.

The fight screen shows a fight on the card table, `screen::table::CardTable`,
and the run's screens show their fights through it, so its public parts,
and the dev screen's, stay as they are. It takes presses and releases at
points, through `FightScreen::press()` and `release()`, so a test,
`tests/screen/FightScreenTests.cpp`, can play it on the recording canvas,
and check what it drew and where, and what a click on it asks.

From Chapter 23, each is a `screen::Pointed`, as every screen is. The fight
screen's `leave()` is the card table's, and the others light and explain
nothing by pointing, so theirs change nothing.

From Chapter 25, the list of problems' note, under its heading, is
`problemNote()`'s, for the device the game runs on: where the game can
quit, where the data files are, to fix them and start the game again, and
that Escape closes it; where it can't, as in a browser, whose Escape closes
nothing, to fix them in the page's data folder and reload the page.
`tests/screen/ProblemListTests.cpp` checks both.

## What It May Use

What every screen may, as the screen part's README says: the rules'
shared headers, `screen/draw`, `sound`, `platform` and SDL, but never
SDL's drawing.

## Where to Start Reading

`FightScreen.h`, the door to the card table, then `DevScreen.h` and
`FightLog.h`, which open over a fight, with `ScrollList.h`, which both
scroll by. `FightChoice.h` is the choice of a practice fight, and
`ProblemList.h` the list of problems. `DebugDraw.h` is what they all draw
with.

## Its Files

- `CMakeLists.txt`: the debug screens' files, in the screen part's library.
- `DebugDraw.cpp`: drawing the debug screens' pieces.
- `DebugDraw.h`: the drawing the debug screens share.
- `DevScreen.cpp`: the dev screen, drawn and clicked.
- `DevScreen.h`: the dev screen.
- `FightChoice.cpp`: the choice of fight, drawn and clicked.
- `FightChoice.h`: the choice of a practice fight.
- `FightLog.cpp`: the fight's log, a page at a time.
- `FightLog.h`: the fight's log.
- `FightScreen.cpp`: handing the card table its fight, clicks and time.
- `FightScreen.h`: a fight on the card table.
- `ProblemList.cpp`: the list of problems, wrapped and scrolled, and its
  note on each device.
- `ProblemList.h`: the list of problems, and its note.
- `ScrollList.cpp`: a list of lines, wrapped and scrolled.
- `ScrollList.h`: a list of lines shown a page at a time.
