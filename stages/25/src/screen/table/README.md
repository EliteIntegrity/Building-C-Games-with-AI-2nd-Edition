# src/screen/table

## What It Does

The card table, from Chapter 17, in the namespace `screen::table`: a fight
as the player sees it, drawn through a Canvas in the palette's colors, lit
by the lamp, and played with a mouse or a finger alike, through points
rather than SDL's events, at times the caller gives, so a test can play it
with no window and no clock. Every fight is shown on it, in a run and in
the practice fights, through the fight screen's door in `screen/debug`.

The table paints the fight's cave over the whole screen, as
`CardTable::setCave()` is told, the upper caves' until then: the game tells
it the run's zone's, or the boss's, every frame, and the practice fights
keep the upper caves'. The cave's floor is `FLOOR`, 452 units down, as the
art orders painted it, and the caver stands on it in `CAVER_BOX`, beside
its panel, and each enemy under its panel, in a square box from
`figureBox()`, bigger the more health it has. The cave, the caver and the
enemies are drawn before the lamplight, and every number, word and card
after it, so the lamp never darkens them. A card's picture is on top of
the card, at its shape, with its cost, its kind and its name over its
edges; a card too small for one, as the card played at an enemy is, has
none. Each hit whose attacker isn't its target is a blow, which crosses the
table from the attacker's chest to the target's in the `BLOW` before its
beat, in `TableBlows.cpp`, so it changes no beat's time; a Bleed isn't one.
From playtest 4, each blow is drawn as the kind it is, in `Blows.h`: the
card's or the move's id says which, in `BlowKinds.cpp`, as a Pick Swing
swings and a Bite bites, and `BlowShapes.cpp` draws each kind with the
canvas's lines, and the mark it leaves for `IMPACT` once it lands. Blows are
drawn over the panels and the hand, so the card played at an enemy, which
waits over its figure, never hides one.

The table plays out what a choice did one event at a time, each at its
beat, as `Timings.h` gives them, so numbers change one at a time, in
order. It plays each event's cue as that event's beat comes; what it
finishes at once, as a press does, or plays out later than `LATE_CUE` in
`Timings.h`, as under the fight's log, plays nothing. From playtest 4, the
hand answers at once while a choice plays out: a press on a card that can
be played, and that no beat still to come takes from the hand, picks it up
or drags it, and with a card picked up, a press where it can be played
plays it, and the playing out runs on. Only the cards about to leave the hand, as at a turn's end, and
presses anywhere else, still finish it at once. The hand as shown and the
View's differ while it plays out, so a card picked up is kept by its place
in the View's hand, and found in the hand as shown by its number.

The buttons, End Turn, Undo and the log's, are drawn as every button is,
in `screen/Buttons.h`, lit while the pointer is on one. The lamp's note as
the Light changes slides out from the lamp along the bar, rather than
rising past the screen's top edge, and an enemy's numbers start under its
panel, over its figure, and sink as they fade, so they never cover its
name, as rising from its health bar did.

It draws up to three enemies in boxes of the usual size, the dead too. A
View with more, as the Swarm Mother's calls make, has only the living in
the row, sharing it in narrower boxes with Tiny text. From playtest 4, an
enemy's intention sits on a plate of its own, darker than its panel and
edged in its kind's color, with a "Next" tab on its top edge, so nobody
takes it for what's happening now; once the enemy has moved, it says
"Done", with no plate. An enemy that won't act shows "Won't act" on its
plate, whatever the Light, and one that has arrived since your last turn
ended has an "Arrived" tab. Where the lamp shows a
move in full, its intention names it, and under the number come the move's
name, from the catalog, and the number's parts, in Tiny text, as a line of
spans, as in "Swoop 3 + Might 2", the parts after the first in brass. A
Trick, which has no number, shows only its name. An attack whose hit lands
more than once says so under them, as in "hits twice". Pointing at
anything, or a long press on it, shows its tip, since a finger can't hover.
From Chapter 23, the long press is the contract's,
`Pointed::LONG_PRESS_TIME`, as `LONG_PRESS` in `Timings.h` says, and the
game calls the table's `leave()` when the pointer goes, which puts away
any tip, a long press's among them, until the pointer moves or presses
again, and ends no press.

## What It May Use

What every screen may, as the screen part's README says: the rules'
shared headers, `screen/draw`, `sound`, `platform` and SDL, but never
SDL's drawing. The run's screens show a fight on the card table, with the
dev screen over it, so the public parts of `screen/debug/FightScreen.h` and
`screen/debug/DevScreen.h` stay as they are.

## Where to Start Reading

`CardTable.h`, the table's front, then `CardTable.cpp` and
`CardTableInput.cpp`. Then how a choice plays out: `Shown.h`,
`Playback.h` and `Timings.h`. Then where everything goes, `TableLayout.h`,
and how it's drawn, `TableDraw.h`, with `TableHero.cpp`,
`TableEnemies.cpp`, `TableEffects.cpp` and `TableBlows.cpp` behind it, and
`Cards.h`, `Icons.h` and `Tips.h`.

## Its Files

- `BlowKinds.cpp`: which kind of blow each card and move strikes.
- `BlowShapes.cpp`: how each kind of blow is drawn, and its mark.
- `Blows.h`: the kinds of blow.
- `CMakeLists.txt`: the card table's files, in the screen part's library.
- `CardTable.cpp`: following the fight, and playing out its events.
- `CardTable.h`: the card table.
- `CardTableInput.cpp`: the mouse, a finger and Ctrl+Z.
- `Cards.cpp`: drawing a card and a pile.
- `Cards.h`: how the table draws a card, and a pile looked through.
- `Icons.cpp`: drawing the icons.
- `Icons.h`: the table's icons.
- `Playback.cpp`: playing out a choice's events, beat by beat.
- `Playback.h`: the playing out of what a choice did.
- `Shown.cpp`: the fight as shown, event by event.
- `Shown.h`: the fight as the table shows it.
- `TableBlows.cpp`: the caver, and the blows that cross the table.
- `TableDraw.h`: how the table draws each of its pieces.
- `TableEffects.cpp`: the numbers that float up, and the banners.
- `TableEnemies.cpp`: drawing the enemies.
- `TableHero.cpp`: drawing the caver's side.
- `TableLayout.cpp`: where the enemies, cards and statuses go.
- `TableLayout.h`: where everything on the table goes.
- `Timings.h`: every timing of the table.
- `Tips.cpp`: what each tip says, and how it's drawn.
- `Tips.h`: what pointing at something explains.
